local catalog = import("catalog", {rootdir = os.scriptdir()}).get()

local function join(lines) return table.concat(lines, "\n") end

local function add(lines, ...)
  for _, line in ipairs({...}) do lines[#lines + 1] = line end
end

local function supports_prop(control, prop) return not prop[4] or prop[4] == control.token end

local function camel(token)
  return (token:gsub("^%l", string.upper):gsub("_(%l)", string.upper))
end

local bindings = catalog.bindings

local function is_a11y(prop) return prop[2]:find("^" .. bindings.a11y_prefix) ~= nil end

local function bind_name(prop)
  if is_a11y(prop) then return (prop[1]:gsub("^a", "")) end
  return bindings.names[prop[2]] or prop[1]
end

local function control_name(control)
  if control.alias then return control.alias end
  if control.stack then return control.stack.name end
  return bindings.controls[control.token] or control.token
end

local parent_set = {}
for _, token in ipairs(bindings.parents) do parent_set[token] = true end

local function is_parent(control) return parent_set[control.token] == true end

local modeled_extra = { XTK_PROP_ITEMS = true, XTK_PROP_GROUPS = true, XTK_PROP_NAV_MODEL = true }

local group_names = {}
for name in pairs(catalog.props) do group_names[#group_names + 1] = name end
table.sort(group_names)

local function find_prop(id)
  for _, name in ipairs(group_names) do
    for _, prop in ipairs(catalog.props[name]) do
      if prop[2] == id and not prop[4] then return prop end
    end
  end
  return nil
end

local function all_props(control)
  local out, seen = {}, {}
  if control.group then
    for _, prop in ipairs(catalog.props[control.group]) do
      if supports_prop(control, prop) then
        out[#out + 1] = prop
        seen[prop[2]] = true
      end
    end
  end
  local override = bindings.extra_props[control.token] or {}
  for _, id in ipairs(control.extra or {}) do
    local prop = nil
    for _, spec in ipairs(override) do
      if spec[2] == id then prop = spec end
    end
    prop = prop or (not modeled_extra[id] and not seen[id] and find_prop(id))
    if prop then out[#out + 1] = prop end
  end
  local names = {}
  for _, prop in ipairs(out) do names[prop[1]] = true end
  for _, spec in ipairs(override) do
    if not names[spec[1]] then out[#out + 1] = spec end
  end
  return out
end

local function plain_props(control)
  local out = {}
  local primary = bindings.primary[control.token]
  for _, prop in ipairs(all_props(control)) do
    if not is_a11y(prop) and prop[2] ~= primary then out[#out + 1] = prop end
  end
  return out
end

local function primary_prop(control)
  if control.no_primary then return nil end
  local id = bindings.primary[control.token]
  if not id then return nil end
  for _, prop in ipairs(all_props(control)) do
    if prop[2] == id then return prop end
  end
  error(control.token .. ": primary property " .. id .. " not supported")
end

local function has_a11y(control)
  for _, prop in ipairs(all_props(control)) do
    if is_a11y(prop) then return true end
  end
  return false
end

local function a11y_props()
  local out = {}
  for _, prop in ipairs(catalog.props.layout) do
    if is_a11y(prop) then out[#out + 1] = prop end
  end
  return out
end

local function prop_by_id(control, id)
  for _, prop in ipairs(all_props(control)) do
    if prop[2] == id then return prop end
  end
  return nil
end

local function covers(control, ids)
  for _, id in ipairs(ids) do
    if not prop_by_id(control, id) then return false end
  end
  return true
end

local function shorthands(control)
  local out = {}
  for _, s in ipairs(bindings.shorthands) do
    if covers(control, s.props) then out[#out + 1] = s end
  end
  return out
end

local function quads(control)
  local out = {}
  for _, q in ipairs(bindings.quads) do
    if covers(control, q.props) then out[#out + 1] = q end
  end
  return out
end

local function find_control(token)
  for _, control in ipairs(catalog.public) do
    if control.token == token then return control end
  end
  error("unknown control " .. token)
end

local function stack_controls()
  local out = {}
  for _, s in ipairs(bindings.stacks) do
    local base = find_control(s.base)
    local copy = {}
    for k, v in pairs(base) do copy[k] = v end
    copy.stack = s
    copy.base_token = base.token
    out[#out + 1] = copy
  end
  return out
end

local function presets(control)
  local out = {}
  for _, p in ipairs(bindings.presets[control_name(control)] or {}) do
    out[#out + 1] = {name = p[1], id = p[2], kind = p[3], value = p[4]}
  end
  return out
end

local function icon_controls()
  local out = {}
  for _, token in ipairs(bindings.icon_variants) do
    local copy = {}
    for k, v in pairs(find_control(token)) do copy[k] = v end
    copy.alias = "icon" .. token
    copy.base_token = token
    copy.no_primary = true
    out[#out + 1] = copy
  end
  return out
end

local function hidden_by_stack(control, prop)
  return control.stack ~= nil and prop[2] == control.stack.prop
end

local invoke_i32 = { list = true, listbox = true, gridview = true, itemsview = true, tree = true }

local function control_events(control)
  local out = {}
  for _, key in ipairs(control.events) do
    local def = catalog.events[key]
    if def.payload ~= "window" then
      if key == "invoke" and invoke_i32[control.token] then
        local copy = {}
        for k, v in pairs(def) do copy[k] = v end
        copy.payload = "i32"
        def = copy
      end
      if key == "select" and control.token == "breadcrumb" then
        local copy = {}
        for k, v in pairs(def) do copy[k] = v end
        copy.token = "onclick"
        def = copy
      end
      out[#out + 1] = def
    end
  end
  return out
end

local function virtualized(control)
  for _, key in ipairs(control.events) do
    if key == "realize" then return true end
  end
  return false
end

local function binding_controls()
  local out = {}
  for _, control in ipairs(catalog.public) do out[#out + 1] = control end
  for _, control in ipairs(stack_controls()) do out[#out + 1] = control end
  for _, control in ipairs(icon_controls()) do out[#out + 1] = control end
  return out
end

local function visible_props(control)
  local out = {}
  for _, prop in ipairs(plain_props(control)) do
    if not hidden_by_stack(control, prop) then out[#out + 1] = prop end
  end
  return out
end

local rust_keywords = {
  ["self"] = true, ["type"] = true, ["loop"] = true, ["move"] = true, ["ref"] = true, ["match"] = true,
  ["mod"] = true, ["use"] = true, ["fn"] = true, ["impl"] = true, ["box"] = true, ["final"] = true,
}

local function rust_ident(name)
  return rust_keywords[name] and (name .. "_") or name
end

local rust_value = {
  bool = {"bool", "self.0.prop(sys::%s, Val::Bool(v));"},
  i32 = {"i32", "self.0.prop(sys::%s, Val::I32(v));"},
  f32 = {"impl Num", "self.0.prop(sys::%s, Val::F32(v.f32()));"},
  f64 = {"impl Num", "self.0.prop(sys::%s, Val::F64(v.f64()));"},
  color = {"u32", "self.0.prop(sys::%s, Val::Color(v));"},
  string = {"impl AsRef<str>", "self.0.text(sys::%s, v.as_ref());"},
  resource = {"u64", "self.0.prop(sys::%s, Val::Resource(v));"},
}

local rust_owned = {
  bool = {"bool", "Value::Bool(v)"},
  i32 = {"i32", "Value::I32(v)"},
  f32 = {"impl Num", "Value::F32(v.f32())"},
  f64 = {"impl Num", "Value::F64(v.f64())"},
  color = {"u32", "Value::Color(v)"},
  string = {"impl AsRef<str>", "Value::Str(v.as_ref().to_owned())"},
  resource = {"u64", "Value::Resource(v)"},
}

local rust_payload = {
  bool = {"bool", "f(payload::bool_(p))"},
  i32 = {"i32", "f(payload::i32_(p))"},
  f32 = {"f32", "f(payload::f32_(p))"},
  f64 = {"f64", "f(payload::f64_(p))"},
  string = {"String", "f(payload::str_(p))"},
  query = {"String, i32", "{ let (a, b) = payload::query(p); f(a, b) }"},
  rating = {"f64, i32", "{ let (a, b) = payload::rating(p); f(a, b) }"},
  index_bool = {"i32, bool", "{ let (a, b) = payload::index_bool(p); f(a, b) }"},
  range = {"f32, f32", "{ let (a, b) = payload::range(p); f(a, b) }"},
  scroll = {"ScrollPos", "f(payload::scroll(p))"},
  move = {"i32, i32", "{ let (a, b) = payload::move_(p); f(a, b) }"},
  key = {"KeyEvent", ""},
}

local function event_method(def)
  return rust_ident((def.token:gsub("^on", "on_")))
end

local function enum_name(c_name) return (c_name:gsub("^Xtk", ""):gsub("^Xent", "")) end

local function variant(member)
  local digits, rest = member:match("^(%d+)(.*)$")
  if digits then member = rest .. digits end
  return (member:lower():gsub("^%l", string.upper):gsub("_(%w)", string.upper))
end

local function sorted_enums()
  local names = {}
  for name in pairs(catalog.enums) do names[#names + 1] = name end
  table.sort(names)
  return names
end

local function rust_enum(c_name)
  local def = catalog.enums[c_name]
  local lines = {
    "#[repr(u32)]",
    "#[derive(Clone, Copy, Debug, PartialEq, Eq, Hash)]",
    "pub enum " .. enum_name(c_name) .. " {",
  }
  for _, member in ipairs(def.members) do
    add(lines, "    " .. variant(member) .. " = sys::" .. def.prefix .. member .. " as u32,")
  end
  add(lines, "}")
  return join(lines)
end

local function rust_method(lines, name, params, body, where)
  add(lines, "    pub fn " .. name .. "(self" .. (params ~= "" and (", " .. params) or "") .. ") -> Self" .. (where or "") .. " {",
    "        " .. body, "        self", "    }")
end

local function rust_prop(lines, prop)
  local name = rust_ident(bind_name(prop))
  if prop.values then
    rust_method(lines, name, "v: " .. enum_name(prop.values), "self.0.prop(sys::" .. prop[2] .. ", Val::Enum(v as u32));")
    return
  end
  local spec = assert(rust_value[prop[3]], prop[3])
  rust_method(lines, name, "v: " .. spec[1], string.format(spec[2], prop[2]))
end

local function rust_event(lines, def)
  if def.payload == "window" then return end
  if def.payload == "key" then
    rust_method(lines, event_method(def), "f: impl Fn(KeyEvent) -> Option<M> + 'static",
      "self.0.on_key(sys::" .. def.id .. ", f);")
    return
  end
  local payload = rust_payload[def.payload]
  if not payload then
    rust_method(lines, event_method(def), "msg: M", "self.0.on_value(sys::" .. def.id .. ", msg);", " where M: Clone")
    return
  end
  rust_method(lines, event_method(def), "f: impl Fn(" .. payload[1] .. ") -> M + 'static",
    "self.0.on(sys::" .. def.id .. ", move |p| " .. payload[2] .. ");")
end

local rust_models = {
  strings = {{"items<S: AsRef<str>>", "items: impl IntoIterator<Item = S>",
    "self.0.model(|_| Model::Strings(items.into_iter().map(|s| s.as_ref().to_owned()).collect()));"}},
  names = {{"names<S: AsRef<str>>", "names: impl IntoIterator<Item = S>",
    "self.0.model(|_| Model::Strings(names.into_iter().map(|s| s.as_ref().to_owned()).collect()));"}},
  tabs = {{"items", "items: &[(Option<&str>, &str)]",
    "self.0.model(|_| Model::Tabs(items.iter().map(|(i, l)| (i.map(str::to_owned), (*l).to_owned())).collect()));"}},
  tree = {{"items", "items: &[TreeNode]", "self.0.model(|_| Model::Tree(items.to_vec()));"}},
  selector = {{"items", "items: &[(Option<&str>, &str, bool)]",
    "self.0.model(|_| Model::Selector(items.iter().map(|(i, t, d)| (i.map(str::to_owned), (*t).to_owned(), *d)).collect()));"}},
  nav = {
    {"items", "items: &[(NavKind, Option<&str>, Option<&str>)]",
      "self.0.model(|m| { let (_, b, t) = nav_parts(m); Model::Nav(items.iter().map(|(k, i, l)| (*k as u32, i.map(str::to_owned), l.map(str::to_owned))).collect(), b, t) });"},
    {"window_titlebar", "v: NavTitleBar", "self.0.model(|m| { let (xs, _, t) = nav_parts(m); Model::Nav(xs, v as u8, t) });"},
    {"app_title", "v: impl AsRef<str>", "self.0.model(|m| { let (xs, b, _) = nav_parts(m); Model::Nav(xs, b, Some(v.as_ref().to_owned())) });"},
  },
}

local rust_menu = {"menu<K: Kids<'ui, M>>", "items: K",
  "let fly = self.0.fresh(sys::XTK_CTRL_MENUFLY, &raw const sys::flux_ctrl_menufly);\n        items.attach(&fly);\n        self.0.kid(fly.id);"}

local rust_extras = {
  radiogroup = {
    {"header", "text: impl AsRef<str>",
      "let t = self.0.fresh(sys::XTK_CTRL_TEXT, &raw const sys::flux_ctrl_text);\n        t.text(sys::XTK_PROP_TEXT, text.as_ref());\n        self.0.kid(t.id);"},
    {"items<S: AsRef<str>>", "items: impl IntoIterator<Item = S>",
      "for label in items {\n            let r = self.0.fresh(sys::XTK_CTRL_RADIO, &raw const sys::flux_ctrl_radio);\n            r.text(sys::XTK_PROP_TEXT, label.as_ref());\n            self.0.kid(r.id);\n        }"},
  },
  dropdown = {rust_menu},
  split = {rust_menu},
  togglesplit = {rust_menu},
}

local function rust_primary(control)
  local primary = primary_prop(control)
  if not primary then return "", "" end
  return "text: impl AsRef<str>", "        c.0.text(sys::" .. primary[2] .. ", text.as_ref());"
end

local function rust_ctor(control, name)
  local params, set = rust_primary(control)
  local token = control.base_token or control.token
  local lines = {
    "impl<'ui, M: 'static> Ui<'ui, M> {",
    "    pub fn " .. rust_ident(control_name(control)) .. "(&self" .. (params ~= "" and (", " .. params) or "") .. ") -> "
      .. name .. "<'ui, M> {",
    "        let c = " .. name .. "(self.el(sys::XTK_CTRL_" .. token:upper() .. ", &raw const sys::flux_ctrl_" .. token .. "));",
  }
  if set ~= "" then add(lines, set) end
  if control.stack then add(lines, "        c.0.prop(sys::" .. control.stack.prop .. ", Val::Enum(sys::" .. control.stack.value .. " as u32));") end
  for _, p in ipairs(presets(control)) do
    local v = p.kind == "bool" and ("Val::Bool(" .. p.value .. ")") or ("Val::Enum(sys::" .. p.value .. " as u32)")
    add(lines, "        c.0.prop(sys::" .. p.id .. ", " .. v .. ");")
  end
  add(lines, "        c", "    }", "}")
  return join(lines)
end

local function rust_control(control)
  local name = camel(control.token)
  local lines = {
    "pub struct " .. name .. "<'ui, M: 'static>(pub(crate) El<'ui, M>);",
    "",
    rust_ctor(control, name),
    "",
    "impl<'ui, M: 'static> " .. name .. "<'ui, M> {",
  }
  rust_method(lines, "key", "key: impl Hash", "self.0.key(crate::ui::hash(key));")
  rust_method(lines, "focus", "token: impl Hash", "self.0.focus(crate::ui::hash(token));")
  rust_method(lines, "child", "kids: impl Kids<'ui, M>", "kids.attach(&self.0);")
  rust_method(lines, "children", "kids: impl Kids<'ui, M>", "kids.attach(&self.0);")
  add(lines,
    "    pub fn extend<K: Kids<'ui, M>>(self, kids: impl IntoIterator<Item = K>) -> Self {",
    "        for kid in kids {",
    "            kid.attach(&self.0);",
    "        }",
    "        self",
    "    }")
  for _, prop in ipairs(plain_props(control)) do rust_prop(lines, prop) end
  for _, s in ipairs(shorthands(control)) do
    local sets = {}
    for _, id in ipairs(s.props) do sets[#sets + 1] = "self.0.prop(sys::" .. id .. ", Val::F32(v.f32()));" end
    rust_method(lines, s.name, "v: impl Num", table.concat(sets, "\n        "))
  end
  for _, q in ipairs(quads(control)) do
    local sets = {}
    for i, id in ipairs(q.props) do sets[#sets + 1] = "self.0.prop(sys::" .. id .. ", Val::F32(" .. ({"l", "t", "r", "b"})[i] .. ".f32()));" end
    rust_method(lines, q.name, "l: impl Num, t: impl Num, r: impl Num, b: impl Num", table.concat(sets, "\n        "))
  end
  if has_a11y(control) then rust_method(lines, "a11y", "a11y: A11y", "self.0.a11y(a11y);") end
  for _, def in ipairs(control_events(control)) do rust_event(lines, def) end
  if virtualized(control) then
    add(lines,
      "    pub fn items<E: Into<El<'ui, M>>>(self, count: usize, item: impl Fn(&Ui<'ui, M>, usize) -> E + 'ui) -> Self {",
      "        self.0.items(count, move |ui, i| item(ui, i).into());",
      "        self",
      "    }",
      "    pub fn groups<E: Into<El<'ui, M>>>(self, counts: &[i32], header: impl Fn(&Ui<'ui, M>, usize) -> E + 'ui) -> Self {",
      "        self.0.groups(counts, move |ui, g| header(ui, g).into());",
      "        self",
      "    }")
  end
  for _, m in ipairs(rust_models[control.model] or {}) do
    add(lines, "    pub fn " .. m[1] .. "(self, " .. m[2] .. ") -> Self {", "        " .. m[3], "        self", "    }")
  end
  for _, m in ipairs(rust_extras[control.token] or {}) do
    add(lines, "    pub fn " .. m[1] .. "(self, " .. m[2] .. ") -> Self {", "        " .. m[3], "        self", "    }")
  end
  add(lines,
    "}",
    "",
    "impl<'ui, M: 'static> From<" .. name .. "<'ui, M>> for El<'ui, M> {",
    "    fn from(c: " .. name .. "<'ui, M>) -> Self {",
    "        c.0",
    "    }",
    "}",
    "",
    "impl<'ui, M: 'static> Kids<'ui, M> for " .. name .. "<'ui, M> {",
    "    fn attach(self, parent: &El<'ui, M>) {",
    "        parent.kid(self.0.id);",
    "    }",
    "}")
  return join(lines)
end

local function rust_a11y()
  local lines = {"impl A11y {"}
  for _, prop in ipairs(a11y_props()) do
    local name = rust_ident(bind_name(prop))
    if prop.values then
      add(lines, "    pub fn " .. name .. "(self, v: " .. enum_name(prop.values) .. ") -> Self {",
        "        self.with(sys::" .. prop[2] .. ", Value::Enum(v as u32))", "    }")
    else
      local spec = rust_owned[prop[3]]
      add(lines, "    pub fn " .. name .. "(self, v: " .. spec[1] .. ") -> Self {",
        "        self.with(sys::" .. prop[2] .. ", " .. spec[2] .. ")", "    }")
    end
  end
  add(lines, "}")
  return join(lines)
end

local function rust()
  local chunks = {
    "#![allow(clippy::unnecessary_cast)]",
    "",
    "use crate::ui::{Model, Val, payload};",
    "use crate::{A11y, El, KeyEvent, Kids, Num, ScrollPos, TreeNode, Ui, Value};",
    "use core::hash::Hash;",
    "use oxent_sys as sys;",
    "",
    "fn nav_parts(m: Option<Box<Model>>) -> (Vec<(u32, Option<String>, Option<String>)>, u8, Option<String>) {",
    "    match m.map(|b| *b) {",
    "        Some(Model::Nav(xs, b, t)) => (xs, b, t),",
    "        _ => (Vec::new(), 0, None),",
    "    }",
    "}",
  }
  for _, name in ipairs(sorted_enums()) do add(chunks, "", rust_enum(name)) end
  add(chunks, "", rust_a11y())
  for _, control in ipairs(catalog.public) do add(chunks, "", rust_control(control)) end
  for _, control in ipairs(stack_controls()) do add(chunks, "", rust_ctor(control, camel(control.base_token))) end
  for _, control in ipairs(icon_controls()) do add(chunks, "", rust_ctor(control, camel(control.base_token))) end
  add(chunks, "", "impl<'ui, M: 'static> Ui<'ui, M> {",
    "    pub fn menusep(&self) -> Menuitem<'ui, M> {",
    "        Menuitem(self.el(sys::XTK_CTRL_MENUITEM, &raw const sys::flux_ctrl_menuitem))",
    "    }",
    "}")
  add(chunks, "")
  return join(chunks)
end

local zig_keywords = {}
for _, word in ipairs({
  "addrspace", "align", "allowzero", "and", "anyframe", "anytype", "asm", "break", "callconv", "catch", "comptime",
  "const", "continue", "defer", "else", "enum", "errdefer", "error", "export", "extern", "fn", "for", "if", "inline",
  "noalias", "nosuspend", "noinline", "opaque", "or", "orelse", "packed", "pub", "resume", "return", "linksection",
  "struct", "suspend", "switch", "test", "threadlocal", "try", "union", "unreachable", "var", "volatile", "while",
}) do zig_keywords[word] = true end

local function zig_ident(name)
  if zig_keywords[name] or not name:match("^[%a_][%w_]*$") then return '@"' .. name .. '"' end
  return name
end

local function zig_field(member)
  local digits, rest = member:match("^(%d+)(.*)$")
  if digits then member = rest .. digits end
  return zig_ident(member:lower())
end

local zig_type = {
  bool = "bool",
  i32 = "i32",
  f32 = "f32",
  f64 = "f64",
  color = "u32",
  string = "[]const u8",
  resource = "u64",
}

local zig_pay = {
  none = "none", bool = "bool", i32 = "i32", f32 = "f32", f64 = "f64", string = "str", query = "query",
  rating = "rating", index_bool = "index_bool", range = "range", scroll = "scroll", move = "move", key = "key",
}

local zig_models = {
  strings = {{"items", "strings", "[]const u8"}},
  names = {{"names", "strings", "[]const u8"}},
  tabs = {{"items", "tabs", "rt.Tab"}},
  selector = {{"items", "selector", "rt.SelectorItem"}},
  nav = {{"items", "nav_items", "NavItem"}, {"window_titlebar", "nav_titlebar", "NavTitleBar"}, {"app_title", "nav_title", "[]const u8"}},
  tree = {{"items", "tree", "rt.TreeNode"}},
}

local zig_extras = {
  radiogroup = {{"items", "rt.RadioItems"}, {"header", "rt.RadioHeader"}},
  dropdown = {{"menu", "rt.Menu"}},
  split = {{"menu", "rt.Menu"}},
  togglesplit = {{"menu", "rt.Menu"}},
}

local function zig_enum(c_name)
  local def = catalog.enums[c_name]
  local lines = {"pub const " .. enum_name(c_name) .. " = enum(c_int) {"}
  for _, member in ipairs(def.members) do
    add(lines, "    " .. zig_field(member) .. " = c." .. def.prefix .. member .. ",")
  end
  add(lines, "};")
  return join(lines)
end

local function zig_prop_type(prop)
  return prop.values and enum_name(prop.values) or assert(zig_type[prop[3]], prop[3])
end

local function zig_decl(lines, name, value)
  add(lines, "        pub const " .. zig_ident(name) .. " = " .. value .. ";")
end

local function zig_ids(ids)
  local out = {}
  for _, id in ipairs(ids) do out[#out + 1] = "c." .. id end
  return ".{ " .. table.concat(out, ", ") .. " }"
end

local function zig_schema(control)
  local lines = {"    pub const " .. zig_ident(control.token) .. " = struct {"}
  zig_decl(lines, "key", "rt.Key")
  zig_decl(lines, "focus", "rt.Focus")
  zig_decl(lines, "children", "rt.Children")
  for _, prop in ipairs(plain_props(control)) do
    zig_decl(lines, bind_name(prop), "rt.PropOf(c." .. prop[2] .. ", " .. zig_prop_type(prop) .. ")")
  end
  for _, s in ipairs(shorthands(control)) do zig_decl(lines, s.name, "rt.ShortOf(" .. zig_ids(s.props) .. ")") end
  for _, q in ipairs(quads(control)) do zig_decl(lines, q.name, "rt.QuadOf(" .. zig_ids(q.props) .. ")") end
  if has_a11y(control) then zig_decl(lines, "a11y", "rt.A11yOf(A11yFields)") end
  for _, def in ipairs(control_events(control)) do
    if def.payload == "key" then
      zig_decl(lines, (def.token:gsub("^on", "on_")), "rt.KeyEventOf(c." .. def.id .. ", KeyEvent)")
    else
      zig_decl(lines, (def.token:gsub("^on", "on_")), "rt.EventOf(c." .. def.id .. ", ." .. zig_pay[def.payload] .. ")")
    end
  end
  if virtualized(control) then zig_decl(lines, "items", "rt.Virtual") end
  for _, p in ipairs(control.extra or {}) do
    if p == "XTK_PROP_GROUPS" then zig_decl(lines, "groups", "rt.Groups") end
  end
  for _, m in ipairs(zig_models[control.model] or {}) do zig_decl(lines, m[1], "rt.ModelOf(." .. m[2] .. ", " .. m[3] .. ")") end
  for _, m in ipairs(zig_extras[control.token] or {}) do zig_decl(lines, m[1], m[2]) end
  add(lines, "    };")
  return join(lines)
end

local function zig_ctor(control)
  local token = control.base_token or control.token
  local primary = primary_prop(control)
  local params = {"ui: anytype"}
  if primary then params[#params + 1] = "label: []const u8" end
  params[#params + 1] = "opts: anytype"
  if is_parent(control) then params[#params + 1] = "children: anytype" end
  local lines = {
    "pub fn " .. zig_ident(control_name(control)) .. "(" .. table.concat(params, ", ") .. ") El {",
    "    const e = rt.build(ui, schema." .. zig_ident(token) .. ", c.XTK_CTRL_" .. token:upper() .. ", &c.flux_ctrl_" .. token .. ", opts);",
  }
  if primary then add(lines, "    rt.primary(ui, e, c." .. primary[2] .. ", label);") end
  if control.stack then
    add(lines, "    rt.enumProp(ui, e, c." .. control.stack.prop .. ", c." .. control.stack.value .. ");")
  end
  for _, p in ipairs(presets(control)) do
    local call = p.kind == "bool" and ("rt.boolProp(ui, e, c." .. p.id .. ", " .. p.value .. ");")
      or ("rt.enumProp(ui, e, c." .. p.id .. ", c." .. p.value .. ");")
    add(lines, "    if (!@hasField(@TypeOf(opts), \"" .. p.name .. "\")) " .. call)
  end
  add(lines, is_parent(control) and "    return rt.kids(ui, e, children);" or "    return e;", "}")
  return join(lines)
end

local function zig()
  local chunks = {
    'pub const c = @import("c");',
    'const rt = @import("runtime.zig");',
    "",
    "pub const Ui = rt.Ui;",
    "pub const El = rt.El;",
    "pub const ScrollPos = rt.ScrollPos;",
    "pub const KeyMod = rt.KeyMod;",
    "pub const KeyEvent = struct {",
    "    code: KeyCode,",
    "    mods: u32,",
    "    pub fn ctrl(self: KeyEvent) bool { return (self.mods & KeyMod.ctrl) != 0; }",
    "    pub fn shift(self: KeyEvent) bool { return (self.mods & KeyMod.shift) != 0; }",
    "    pub fn alt(self: KeyEvent) bool { return (self.mods & KeyMod.alt) != 0; }",
    "    pub fn meta(self: KeyEvent) bool { return (self.mods & KeyMod.meta) != 0; }",
    "    pub fn repeat(self: KeyEvent) bool { return (self.mods & KeyMod.repeat) != 0; }",
    "};",
    "pub const Value = rt.Value;",
    "pub const Theme = rt.Theme;",
    "pub const Backdrop = rt.Backdrop;",
    "pub const Window = rt.Window;",
    "pub const Channel = rt.Channel;",
    "pub const Tab = rt.Tab;",
    "pub const SelectorItem = rt.SelectorItem;",
    "pub const TreeNode = rt.TreeNode;",
    "pub const run = rt.run;",
    "pub const app = rt.app;",
    "pub const map = rt.map;",
    "pub const memo = rt.memo;",
    "pub const static = rt.static;",
    "pub const region = rt.region;",
    "pub const invalidate = rt.invalidate;",
    "pub const currentWindow = rt.currentWindow;",
    "pub const allocator = rt.allocator;",
    "pub const compose = rt.compose;",
    "pub const Str = rt.Str;",
    "pub const Style = rt.Style;",
    "pub const sep = rt.sep;",
    "pub fn menusep(ui: anytype) El {",
    "    return rt.build(ui, schema.menuitem, c.XTK_CTRL_MENUITEM, &c.flux_ctrl_menuitem, .{});",
    "}",
    "pub const MotionOpts = rt.MotionOpts;",
    "pub const styled = rt.styled;",
    "pub const motion = rt.motion;",
    "pub const connected = rt.connected;",
    "pub const connectedCoord = rt.connectedCoord;",
    "pub const hot = @import(\"hot.zig\");",
    "",
    "pub const NavItem = struct { kind: NavKind, icon: ?[]const u8 = null, label: ?[]const u8 = null };",
    "",
    "pub fn navTransition(prev: anytype, next: anytype, mode: NavPaneMode) NavTransitionKind {",
    "    const r = c.xtk_nav_recommended_transition(@intCast(@intFromEnum(prev)), @intCast(@intFromEnum(next)), @intCast(@intFromEnum(mode)));",
    "    return @enumFromInt(@as(c_int, @intCast(r)));",
    "}",
  }
  for _, name in ipairs(sorted_enums()) do add(chunks, "", zig_enum(name)) end
  add(chunks, "", "pub const Key = KeyCode;")
  local a11y = {"pub const A11yFields = struct {"}
  for _, prop in ipairs(a11y_props()) do
    add(a11y, "    pub const " .. zig_ident(bind_name(prop)) .. " = rt.PropOf(c." .. prop[2] .. ", " .. zig_prop_type(prop) .. ");")
  end
  add(a11y, "};")
  add(chunks, "", join(a11y), "", "pub const schema = struct {")
  for _, control in ipairs(catalog.public) do add(chunks, zig_schema(control)) end
  add(chunks, "};")
  for _, control in ipairs(binding_controls()) do add(chunks, "", zig_ctor(control)) end
  add(chunks, "")
  return join(chunks)
end

local py_keywords = {}
for _, word in ipairs({
  "False", "None", "True", "and", "as", "assert", "async", "await", "break", "class", "continue", "def", "del",
  "elif", "else", "except", "finally", "for", "from", "global", "if", "import", "in", "is", "lambda", "nonlocal",
  "not", "or", "pass", "raise", "return", "try", "while", "with", "yield",
}) do py_keywords[word] = true end

local function py_ident(name) return py_keywords[name] and (name .. "_") or name end

local function py_member(member)
  local digits, rest = member:match("^(%d+)(.*)$")
  return digits and (rest .. digits) or member
end

local py_kind = {
  bool = {"K_BOOL", "bool"},
  i32 = {"K_I32", "int"},
  f32 = {"K_F32", "float"},
  f64 = {"K_F64", "float"},
  enum = {"K_ENUM", nil},
  color = {"K_COLOR", "int"},
  string = {"K_STRING", "str"},
  resource = {"K_RESOURCE", "int"},
}

local py_payload = {
  none = {"P_NONE", "Msg"},
  bool = {"P_BOOL", "Msg | Callable[[bool], Msg]"},
  i32 = {"P_I32", "Msg | Callable[[int], Msg]"},
  f32 = {"P_F32", "Msg | Callable[[float], Msg]"},
  f64 = {"P_F64", "Msg | Callable[[float], Msg]"},
  string = {"P_STRING", "Msg | Callable[[str], Msg]"},
  query = {"P_QUERY", "Msg | Callable[[str, int], Msg]"},
  rating = {"P_RATING", "Msg | Callable[[float, int], Msg]"},
  index_bool = {"P_INDEX_BOOL", "Msg | Callable[[int, bool], Msg]"},
  range = {"P_RANGE", "Msg | Callable[[float, float], Msg]"},
  scroll = {"P_SCROLL", "Msg | Callable[[ScrollPos], Msg]"},
  move = {"P_MOVE", "Msg | Callable[[int, int], Msg]"},
  key = {"P_KEY", "Msg | Callable[[KeyEvent], Msg | None]"},
}

local function py_event_name(def) return py_ident((def.token:gsub("^on", "on_"))) end

local function py_literal(member) return '"' .. py_member(member):lower() .. '"' end

local function py_prop_entry(prop)
  local enum = prop.values and ("_E_" .. enum_name(prop.values)) or "None"
  return string.format("(%s, %s, %s)", prop[2], py_kind[prop[3]][1], enum)
end

local function py_ids(list)
  local out = {}
  for _, s in ipairs(list) do
    for _, id in ipairs(s.props) do out[#out + 1] = id end
  end
  return out
end

local function cython_ids()
  local lines = {'cdef extern from "xtk/xtk.h":', "    enum:"}
  local seen = {}
  local function declare(name)
    if not seen[name] then
      seen[name] = true
      add(lines, "        " .. name)
    end
  end
  for _, control in ipairs(catalog.public) do
    declare("XTK_CTRL_" .. control.token:upper())
    for _, prop in ipairs(all_props(control)) do declare(prop[2]) end
    for _, def in ipairs(control_events(control)) do declare(def.id) end
  end
  for _, name in ipairs(sorted_enums()) do
    local def = catalog.enums[name]
    for _, member in ipairs(def.members) do declare(def.prefix .. member) end
  end
  for _, id in ipairs(py_ids(bindings.shorthands)) do declare(id) end
  for _, id in ipairs(py_ids(bindings.quads)) do declare(id) end
  for _, s in ipairs(bindings.stacks) do
    declare(s.prop)
    declare(s.value)
  end
  for _, id in ipairs({"XTK_CTRL_LISTITEM", "XTK_CTRL_GROUPHEADER", "XTK_PROP_GROUPS", "XTK_PROP_REALIZED_FIRST", "XTK_PROP_ITEM_COUNT", "XTK_PROP_ITEM_HEIGHT",
    "XTK_PROP_ENABLED", "XTK_PROP_TAB_STOP", "XTK_PROP_TAB_INDEX", "XTK_PROP_TAB_NAV",
    "XTK_EVENT_REALIZE", "XTK_EVENT_KEY_DOWN", "XTK_EVENT_KEY_UP",
    "XTK_KEY_MOD_NONE", "XTK_KEY_MOD_SHIFT", "XTK_KEY_MOD_CTRL", "XTK_KEY_MOD_ALT", "XTK_KEY_MOD_META", "XTK_KEY_MOD_REPEAT",
    "XTK_PROP_STYLE_BG", "XTK_PROP_STYLE_BORDER", "XTK_PROP_STYLE_RADIUS",
    "XTK_PROP_STYLE_BORDER_W", "XTK_PROP_STYLE_OPACITY", "XTK_PROP_STYLE_TX", "XTK_PROP_STYLE_TY", "XTK_PROP_STYLE_SX",
    "XTK_PROP_STYLE_SY", "XTK_PROP_STYLE_ROTATION", "XTK_PROP_MOTION_IMPLICIT", "XTK_PROP_MOTION_ENTER_EXIT",
    "XTK_PROP_CONNECTED_CONFIG", "XTK_PROP_CONNECTED_KEY", "XTK_PROP_CONNECTED_COORD"}) do declare(id) end
  add(lines, "")
  return join(lines)
end

local function py_dict(entries) return "{" .. table.concat(entries, ", ") .. "}" end

local function py_spec(control)
  local props, events, short = {}, {}, {}
  for _, prop in ipairs(visible_props(control)) do
    props[#props + 1] = string.format('"%s": %s', py_ident(bind_name(prop)), py_prop_entry(prop))
  end
  for _, def in ipairs(control_events(control)) do
    events[#events + 1] = string.format('"%s": (%s, %s)', py_event_name(def), def.id, py_payload[def.payload][1])
  end
  for _, s in ipairs(shorthands(control)) do
    short[#short + 1] = string.format('"%s": (%s,)', s.name, table.concat(s.props, ", "))
  end
  for _, q in ipairs(quads(control)) do
    short[#short + 1] = string.format('"%s": (%s,)', q.name, table.concat(q.props, ", "))
  end
  local primary = primary_prop(control)
  local pre = {}
  if control.stack then pre[#pre + 1] = string.format("(%s, K_ENUM, %s)", control.stack.prop, control.stack.value) end
  for _, p in ipairs(presets(control)) do
    local v = p.kind == "bool" and (p.value == "true" and "True" or "False") or p.value
    pre[#pre + 1] = string.format("(%s, %s, %s)", p.id, p.kind == "bool" and "K_BOOL" or "K_ENUM", v)
  end
  local preset = #pre > 0 and ("(" .. table.concat(pre, ", ") .. ",)") or "()"
  return string.format("Spec(XTK_CTRL_%s, %s, %s, %s, %s, %s, %s, %s, %s)", (control.base_token or control.token):upper(),
    py_dict(props), py_dict(events), virtualized(control) and "True" or "False",
    control.model and ('"' .. control.model .. '"') or "None",
    primary and ("(" .. primary[2] .. ", " .. py_kind[primary[3]][1] .. ")") or "None",
    py_dict(short), preset, has_a11y(control) and "True" or "False")
end

local function spec_name(control) return "SPEC_" .. control_name(control):upper() end

local function cython_pxi()
  local lines = {}
  for _, name in ipairs(sorted_enums()) do
    local def = catalog.enums[name]
    add(lines, "", "", "class " .. enum_name(name) .. "(IntEnum):")
    for _, member in ipairs(def.members) do
      add(lines, "    " .. py_member(member) .. " = " .. def.prefix .. member)
    end
    local entries = {}
    for _, member in ipairs(def.members) do entries[#entries + 1] = py_literal(member) .. ": " .. def.prefix .. member end
    add(lines, "", "", "_E_" .. enum_name(name) .. " = " .. py_dict(entries))
  end
  local a11y = {}
  for _, prop in ipairs(a11y_props()) do
    a11y[#a11y + 1] = string.format('"%s": %s', py_ident(bind_name(prop)), py_prop_entry(prop))
  end
  add(lines, "", "", "A11Y_FIELDS = " .. py_dict(a11y), "", "")
  for _, control in ipairs(binding_controls()) do add(lines, spec_name(control) .. " = " .. py_spec(control)) end
  add(lines, "", "Key = KeyCode", "")
  return join(lines)
end

local function cython_py()
  local lines = {
    "from typing import NamedTuple",
    "",
    "from ._reconcile import el as _el",
  }
  local specs = {}
  for _, control in ipairs(binding_controls()) do specs[#specs + 1] = spec_name(control) end
  add(lines, "from ._reconcile import " .. table.concat(specs, ", "))
  add(lines, "", "", "class TreeNode(NamedTuple):",
    "    text: str",
    "    icon: str | None = None",
    "    expanded: bool = False",
    "    disabled: bool = False",
    "    checked: bool = False",
    "    children: tuple = ()")
  add(lines, "", "", "def menusep():", "    return menuitem()", "", "",
    "sep = object()", "", "",
    "def _menu(entries):",
    "    items = []",
    "    for entry in entries:",
    "        if entry is sep:",
    "            items.append(menuitem())",
    "        else:",
    "            entry = dict(entry)",
    "            items.append(menuitem(entry.pop(\"label\"), **entry))",
    "    return menufly(*items)")
  for _, control in ipairs(binding_controls()) do
    local name = py_ident(control_name(control))
    if control.token == "radiogroup" then
      add(lines, "", "", "def " .. name .. "(*children, header=None, items=None, **kw):",
        "    kids = ([text(header)] if header else []) + [radio(label) for label in items or ()]",
        "    return _el(" .. spec_name(control) .. ", tuple(kids) + children, kw)")
    elseif control.token == "dropdown" or control.token == "split" or control.token == "togglesplit" then
      add(lines, "", "", "def " .. name .. "(*children, menu=None, **kw):",
        "    kids = children + ((_menu(menu),) if menu else ())",
        "    return _el(" .. spec_name(control) .. ", kids, kw)")
    else
      add(lines, "", "", "def " .. name .. "(*children, **kw):",
        "    return _el(" .. spec_name(control) .. ", children, kw)")
    end
  end
  add(lines, "")
  return join(lines)
end

local py_models = {
  strings = {"items: Sequence[str] | None = None"},
  names = {"names: Sequence[str] | None = None"},
  tabs = {"items: Sequence[str | tuple[str | None, str]] | None = None"},
  selector = {"items: Sequence[str | tuple[str | None, str] | tuple[str | None, str, bool]] | None = None"},
  tree = {"items: Sequence[TreeNode] | None = None"},
  nav = {
    "items: Sequence[NavKind | tuple[NavKind, str | None, str | None]] | None = None",
    "titlebar: NavTitleBar | None = None",
    "title: str | None = None",
  },
}

local function py_type(prop)
  if not prop.values then return py_kind[prop[3]][2] end
  local lits = {}
  for _, member in ipairs(catalog.enums[prop.values].members) do lits[#lits + 1] = py_literal(member) end
  return enum_name(prop.values) .. " | Literal[" .. table.concat(lits, ", ") .. "]"
end

local function pyi_params(control)
  local params = {}
  local primary = primary_prop(control)
  if primary then
    params[#params + 1] = py_ident(bind_name(primary)) .. ": " .. py_type(primary) .. " | El[Msg] | None = None"
    params[#params + 1] = "/"
  end
  params[#params + 1] = "*children: El[Msg] | None"
  params[#params + 1] = "key: int | str | None = None"
  params[#params + 1] = "focus: bool | int | str | None = None"
  for _, prop in ipairs(visible_props(control)) do
    params[#params + 1] = py_ident(bind_name(prop)) .. ": " .. py_type(prop) .. " | None = None"
  end
  for _, s in ipairs(shorthands(control)) do params[#params + 1] = s.name .. ": float | None = None" end
  for _, q in ipairs(quads(control)) do
    params[#params + 1] = q.name .. ": tuple[float, float, float, float] | None = None"
  end
  if has_a11y(control) then params[#params + 1] = "a11y: A11y | None = None" end
  for _, def in ipairs(control_events(control)) do
    params[#params + 1] = py_event_name(def) .. ": " .. py_payload[def.payload][2] .. " | None = None"
  end
  if virtualized(control) then params[#params + 1] = "virtual: Items[Msg] | None = None" 
    params[#params + 1] = "groups: tuple[Sequence[int], Callable[[int], El[Msg]]] | None = None"
  end
  for _, param in ipairs(py_models[control.model] or {}) do params[#params + 1] = param end
  return params
end

local function pyi_a11y()
  local params = {"self", "*"}
  for _, prop in ipairs(a11y_props()) do
    params[#params + 1] = py_ident(bind_name(prop)) .. ": " .. py_type(prop) .. " | None = None"
  end
  return {"class A11y:", "    def __init__(", "        " .. table.concat(params, ",\n        ") .. ",", "    ) -> None: ..."}
end

local function cython_pyi()
  local lines = {
    "from collections.abc import Callable, Mapping, Sequence",
    "from enum import IntEnum",
    "from typing import Any, Final, Generic, Literal, NamedTuple, TypeVar",
    "",
    "from ._reconcile import KeyEvent, KeyMod, ScrollPos",
    "",
    'Msg = TypeVar("Msg")',
    'Sub = TypeVar("Sub")',
    "",
    "",
    "class El(Generic[Msg]): ...",
    "",
    "",
    "class Items(Generic[Msg]): ...",
    "",
    "",
    "class TreeNode(NamedTuple):",
    "    text: str",
    "    icon: str | None = ...",
    "    expanded: bool = ...",
    "    disabled: bool = ...",
    "    checked: bool = ...",
    "    children: tuple[TreeNode, ...] = ...",
    "Sep = object",
    "sep: Final[Sep]",
    "def menusep() -> El[Any]: ...",
    "def items(count: int, item: Callable[[int], El[Msg]], /) -> Items[Msg]: ...",
    "def map_msg(f: Callable[[Sub], Msg], el: El[Sub], /) -> El[Msg]: ...",
    "def memo(key: object, revision: object, build: Callable[[], El[Msg]], /) -> El[Msg]: ...",
    "def static(key: object, build: Callable[[], El[Msg]], /) -> El[Msg]: ...",
    "def region(key: object, build: Callable[[], El[Msg]], /) -> El[Msg]: ...",
    "def invalidate(key: object, /) -> bool: ...",
    "def set_backdrop(backdrop: Backdrop | int, /) -> bool: ...",
    "def image_source(path: str, /) -> int: ...",
    "def animations_enabled() -> bool: ...",
    "def set_animations(mode: int, /) -> None: ...",
    "def styled(el: El[Msg], *, bg: int | None = None, border: int | None = None, radius: float | None = None, border_w: float | None = None, opacity: float | None = None, tx: float | None = None, ty: float | None = None, sx: float | None = None, sy: float | None = None, rot: float | None = None) -> El[Msg]: ...",
    "def motion(el: El[Msg], *, implicit_mask: int = 0, opacity_dur: float = 0, transform_dur: float = 0, brush_dur: float = 0, enter_exit: ThemeTransitionKind | int | None = None) -> El[Msg]: ...",
    "def connected(el: El[Msg], key: str, kind: ConnectedKind | int, /) -> El[Msg]: ...",
    "def connected_coord(el: El[Msg], key: str, /) -> El[Msg]: ...",
    "def nav_transition(prev: int, next: int, mode: NavPaneMode | int, /) -> int: ...",
    "def set_backdrop(backdrop: Backdrop | int, /) -> bool: ...",
    "def nav_transition(prev: int, next: int, mode: NavPaneMode | int, /) -> int: ...",
    "",
    "",
  }
  for _, l in ipairs(pyi_a11y()) do add(lines, l) end
  for _, name in ipairs(sorted_enums()) do
    add(lines, "", "", "class " .. enum_name(name) .. "(IntEnum):")
    for _, member in ipairs(catalog.enums[name].members) do add(lines, "    " .. py_member(member) .. ": int") end
  end
  add(lines, "", "", "Key = KeyCode")
  for _, control in ipairs(binding_controls()) do
    local params = pyi_params(control)
    if control.token == "radiogroup" then
      params[#params + 1] = "header: str | None = None"
      params[#params + 1] = "items: Sequence[str] | None = None"
    elseif control.token == "dropdown" or control.token == "split" or control.token == "togglesplit" then
      params[#params + 1] = "menu: Sequence[Mapping[str, Any] | Sep] | None = None"
    end
    add(lines, "", "", "def " .. py_ident(control_name(control)) .. "(",
      "    " .. table.concat(params, ",\n    ") .. ",", ") -> El[Msg]: ...")
  end
  add(lines, "")
  return join(lines)
end

local function cython(out)
  io.writefile(path.join(out, "_ids.pxi"), cython_ids())
  io.writefile(path.join(out, "_controls.pxi"), cython_pxi())
  io.writefile(path.join(out, "_controls.py"), cython_py())
  io.writefile(path.join(out, "_controls.pyi"), cython_pyi())
end

local hs_keywords = {}
for _, word in ipairs({
  "case", "class", "data", "default", "deriving", "do", "else", "foreign", "if", "import", "in", "infix", "infixl",
  "infixr", "instance", "let", "module", "newtype", "of", "then", "type", "where", "forall", "mdo", "rec", "proc",
}) do hs_keywords[word] = true end

local hs_prelude = {}
for word in ([[
all and any appendFile asTypeOf break concat concatMap const curry cycle drop dropWhile either error
errorWithoutStackTrace even filter flip fromIntegral fst gcd getChar getContents getLine head id init interact
ioError iterate last lcm lex lines lookup map mapM_ maybe not notElem odd or otherwise print putChar putStr putStrLn
read readFile readIO readLn readParen reads realToFrac repeat replicate reverse scanl scanl1 scanr scanr1 seq
sequence_ showChar showParen showString shows snd span splitAt subtract tail take takeWhile uncurry undefined unlines
until unwords unzip unzip3 userError words writeFile zip zip3 zipWith zipWith3 abs acos acosh asin asinh atan atan2
atanh ceiling compare cos cosh decodeFloat div divMod elem encodeFloat enumFrom enumFromThen enumFromThenTo
enumFromTo exp exponent fail floatDigits floatRadix floatRange floor fmap foldMap foldl foldl' foldl1 foldr foldr1
fromEnum fromInteger fromRational isDenormalized isIEEE isInfinite isNaN isNegativeZero length liftA2 log logBase mapM
mappend max maxBound maximum mconcat mempty min minBound minimum mod negate null pi pred product properFraction pure
quot quotRem readList readsPrec recip rem return round scaleFloat sequence sequenceA show showList showsPrec
significand signum sin sinh sqrt succ sum tan tanh toEnum toInteger toRational traverse truncate
]]):gmatch("%S+") do hs_prelude[word] = true end

local function hs_ident(name) return hs_keywords[name] and (name .. "_") or name end

local hs_tags = {text = "TextBlock"}

local function hs_tag(control)
  local token = control.base_token or control.token
  return hs_tags[token] or camel(token)
end

local function hs_variant(c_name, member)
  local digits, rest = member:match("^(%d+)(.*)$")
  if digits then member = rest .. digits end
  return variant(member)
end

local function hs_ctor(c_name, member) return enum_name(c_name) .. hs_variant(c_name, member) end

local function hs_label(c_name, member) return (hs_variant(c_name, member):gsub("^%u", string.lower)) end

local hs_kind = {
  bool = {"P.Bool", "VBool v"},
  i32 = {"P.Int", "VI32 (P.fromIntegral v)"},
  f32 = {"P.Float", "VF32 v"},
  f64 = {"P.Double", "VF64 v"},
  color = {"Word32", "VColor v"},
  string = {"T.Text", "VStr v"},
  resource = {"Word64", "VRes v"},
}

local hs_payload = {
  bool = {"P.Bool", "HBool"},
  i32 = {"P.Int", "HI32"},
  f32 = {"P.Float", "HF32"},
  f64 = {"P.Double", "HF64"},
  string = {"T.Text", "HStr"},
  query = {"QueryEvent", "HQuery"},
  rating = {"RatingEvent", "HRating"},
  index_bool = {"IndexBoolEvent", "HIndexBool"},
  range = {"RangeEvent", "HRange"},
  scroll = {"ScrollPos", "HScroll"},
  move = {"MoveEvent", "HMove"},
}

local function hs_value(prop)
  if prop.values then return enum_name(prop.values), "VEnum (toC v)" end
  local spec = hs_kind[prop[3]]
  return spec[1], spec[2]
end

local function hs_signature(control)
  local name = hs_ident(control_name(control))
  local tag = hs_tag(control)
  local primary = primary_prop(control)
  local args, params, ops = {}, {}, {}
  if primary then
    args[#args + 1] = "T.Text"
    params[#params + 1] = "t"
    ops[#ops + 1] = "prop #{const " .. primary[2] .. "} (VStr t)"
  end
  if control.stack then ops[#ops + 1] = "prop #{const " .. control.stack.prop .. "} (VEnum #{const " .. control.stack.value .. "})" end
  for _, p in ipairs(presets(control)) do
    local v = p.kind == "bool" and ("VBool " .. (p.value == "true" and "P.True" or "P.False")) or ("VEnum #{const " .. p.value .. "}")
    ops[#ops + 1] = "prop #{const " .. p.id .. "} (" .. v .. ")"
  end
  args[#args + 1] = "[Attr " .. tag .. " msg]"
  params[#params + 1] = "as"
  local kids = "[]"
  if is_parent(control) then
    args[#args + 1] = "[El msg]"
    params[#params + 1] = "ks"
    kids = "ks"
  elseif control.token == "dropdown" or control.token == "split" or control.token == "togglesplit" then
    args[#args + 1] = "[El msg]"
    params[#params + 1] = "ks"
    kids = "(case ks of { [] -> []; _ -> [element #{const XTK_CTRL_MENUFLY} [] ks] })"
  end
  local attrs = #ops > 0 and ("(" .. table.concat(ops, " : ") .. " : as)") or "as"
  return {
    name .. " :: " .. table.concat(args, " -> ") .. " -> El msg",
    name .. " " .. table.concat(params, " ") .. " = element #{const XTK_CTRL_" .. (control.base_token or control.token):upper()
      .. "} " .. attrs .. " " .. kids,
  }
end

local function haskell_controls()
  local lines = {
    "{-# LANGUAGE DataKinds #-}",
    "{-# LANGUAGE NoImplicitPrelude #-}",
    "",
    "module Xent.Controls where",
    "",
    "#include \"xtk/xtk.h\"",
    "#include \"xtk/xtk_catalog.h\"",
    "",
    "import qualified Prelude as P",
    "import qualified Data.Text as T",
    "import Data.Bits ((.&.))",
    "import Data.Word (Word32)",
    "import GHC.OverloadedLabels (IsLabel (..))",
    "import Xent.Runtime (Attr, El, Value (..), XEnum (..), element, prop)",
  }
  add(lines, "",
    "data KeyEvent = KeyEvent",
    "  { keyCode :: !KeyCode",
    "  , keyCtrl :: !P.Bool",
    "  , keyShift :: !P.Bool",
    "  , keyAlt :: !P.Bool",
    "  , keyMeta :: !P.Bool",
    "  , keyRepeat :: !P.Bool",
    "  } deriving (P.Eq, P.Show)",
    "",
    "decodeKeyEvent :: Word32 -> Word32 -> KeyEvent",
    "decodeKeyEvent c m = KeyEvent",
    "  { keyCode = if c P.<= P.fromIntegral (P.fromEnum (P.maxBound :: KeyCode)) then P.toEnum (P.fromIntegral c) else KeyCodeNone",
    "  , keyCtrl = (m .&. #{const XTK_KEY_MOD_CTRL}) P./= 0",
    "  , keyShift = (m .&. #{const XTK_KEY_MOD_SHIFT}) P./= 0",
    "  , keyAlt = (m .&. #{const XTK_KEY_MOD_ALT}) P./= 0",
    "  , keyMeta = (m .&. #{const XTK_KEY_MOD_META}) P./= 0",
    "  , keyRepeat = (m .&. #{const XTK_KEY_MOD_REPEAT}) P./= 0",
    "  }")
  for _, name in ipairs(sorted_enums()) do
    local def = catalog.enums[name]
    local ctors = {}
    for _, member in ipairs(def.members) do ctors[#ctors + 1] = hs_ctor(name, member) end
    add(lines, "", "data " .. enum_name(name), "  = " .. table.concat(ctors, "\n  | "),
      "  deriving (P.Eq, P.Ord, P.Show, P.Enum, P.Bounded)", "",
      "instance XEnum " .. enum_name(name) .. " where")
    for _, member in ipairs(def.members) do
      add(lines, "  toC " .. hs_ctor(name, member) .. " = #{const " .. def.prefix .. member .. "}")
    end
    for _, member in ipairs(def.members) do
      add(lines, "", "instance IsLabel \"" .. hs_label(name, member) .. "\" " .. enum_name(name) .. " where",
        "  fromLabel = " .. hs_ctor(name, member))
    end
  end
  for _, control in ipairs(catalog.public) do add(lines, "", "data " .. hs_tag(control)) end
  for _, control in ipairs(binding_controls()) do
    local sig = hs_signature(control)
    add(lines, "", sig[1], sig[2])
  end
  add(lines, "",
    "menusep :: El msg",
    "menusep = element #{const XTK_CTRL_MENUITEM} [] []", "",
    "radiogroupOf :: P.Maybe T.Text -> [T.Text] -> [Attr Radiogroup msg] -> El msg",
    "radiogroupOf header items as = element #{const XTK_CTRL_RADIOGROUP} as (hd header P.++ P.map one items)",
    "  where",
    "    hd P.Nothing = []",
    "    hd (P.Just h) = [text h []]",
    "    one t = radio t []")
  add(lines, "")
  return join(lines)
end

local function hs_event_name(def)
  return hs_ident((def.token:gsub("^on(%l)", function(ch) return "on" .. ch:upper() end)))
end

local hs_models = {
  strings = {{"items", "[T.Text]", "model (MStrings v)"}},
  names = {{"names", "[T.Text]", "model (MStrings v)"}},
  tabs = {{"items", "[(P.Maybe T.Text, T.Text)]", "model (MTabs v)"}},
  selector = {{"items", "[(P.Maybe T.Text, T.Text, P.Bool)]", "model (MSelector v)"}},
  tree = {{"items", "[TreeNode]", "model (MTree v)"}},
  nav = {
    {"items", "[(NavKind, P.Maybe T.Text, P.Maybe T.Text)]", "navItems [(toC k, i, l) | (k, i, l) <- v]"},
    {"windowTitlebar", "NavTitleBar", "navTitlebar (P.fromEnum v)"},
    {"appTitle", "T.Text", "navTitle v"},
  },
}

local function hs_quad_body(q)
  local parts = {}
  for i, id in ipairs(q.props) do parts[#parts + 1] = "(#{const " .. id .. "}, VF32 " .. ({"l", "t", "r", "b"})[i] .. ")" end
  return "props [" .. table.concat(parts, ", ") .. "]"
end

local function attr_groups()
  local order, groups = {}, {}
  local function slot(name)
    if not groups[name] then
      groups[name] = {}
      order[#order + 1] = name
    end
    return groups[name]
  end
  local function put(name, inst)
    local g = slot(name)
    for _, have in ipairs(g) do
      if have.tag == inst.tag then return end
    end
    g[#g + 1] = inst
  end
  for _, control in ipairs(catalog.public) do
    local tag = hs_tag(control)
    for _, prop in ipairs(plain_props(control)) do
      local vtype, value = hs_value(prop)
      put(hs_ident(bind_name(prop)), {tag = tag, vtype = vtype, body = "prop #{const " .. prop[2] .. "} (" .. value .. ")"})
    end
    for _, s in ipairs(shorthands(control)) do
      local parts = {}
      for _, id in ipairs(s.props) do parts[#parts + 1] = "(#{const " .. id .. "}, VF32 v)" end
      put(s.name, {tag = tag, vtype = "P.Float", body = "props [" .. table.concat(parts, ", ") .. "]"})
    end
    for _, q in ipairs(quads(control)) do put(q.name, {tag = tag, quad = true, body = hs_quad_body(q)}) end
    for _, m in ipairs(hs_models[control.model] or {}) do put(m[1], {tag = tag, vtype = m[2], body = m[3]}) end
    if has_a11y(control) then put("a11y", {tag = tag, vtype = "[A11y]", body = "a11yAttr v"}) end
    for _, def in ipairs(control_events(control)) do
      do
        local payload = hs_payload[def.payload]
        local event = "#{const " .. def.id .. "}"
        if def.payload == "key" then
          put(hs_event_name(def), {tag = tag, vtype = "KeyEvent", key_handler = true, body = "on " .. event .. " (HKey (\\c m -> f (decodeKeyEvent c m)))"})
        elseif payload then
          put(hs_event_name(def), {tag = tag, vtype = payload[1], handler = true, body = "on " .. event .. " (" .. payload[2] .. " f)"})
        else
          put(hs_event_name(def), {tag = tag, vtype = nil, msg = true, body = "on " .. event .. " (HValue m)"})
        end
      end
    end
  end
  return order, groups
end

local function uniform(group)
  for _, inst in ipairs(group) do
    if inst.vtype ~= group[1].vtype or inst.body ~= group[1].body or inst.quad ~= group[1].quad or inst.key_handler ~= group[1].key_handler then return false end
  end
  return true
end

local function mixed_form(group)
  local has_msg, has_handler = false, false
  for _, inst in ipairs(group) do
    has_msg = has_msg or inst.msg
    has_handler = has_handler or inst.handler
  end
  return has_msg and has_handler
end

local function method_sig(name, inst, vtype)
  if inst.quad then return name .. " :: P.Float -> P.Float -> P.Float -> P.Float -> Attr c msg", name .. " l t r b" end
  if inst.msg then return name .. " :: msg -> Attr c msg", name .. " m" end
  if inst.key_handler then return name .. " :: (" .. vtype .. " -> P.Maybe msg) -> Attr c msg", name .. " f" end
  if inst.handler then return name .. " :: (" .. vtype .. " -> msg) -> Attr c msg", name .. " f" end
  return name .. " :: " .. vtype .. " -> Attr c msg", name .. " v"
end

local function class_name(name) return "Has" .. (name:gsub("_$", ""):gsub("^%l", string.upper)) end

local function haskell_attr()
  local lines = {
    "{-# LANGUAGE NoImplicitPrelude #-}",
    "{-# LANGUAGE TypeFamilies #-}",
    "",
    "module Xent.Attr where",
    "",
    "#include \"xtk/xtk.h\"",
    "",
    "import qualified Prelude as P",
    "import qualified Data.Text as T",
    "import Data.Word (Word32, Word64)",
    "import Xent.Controls hiding (" .. "%HIDE%" .. ")",
    "import Xent.Runtime",
  }
  local order, groups = attr_groups()
  local hide = {}
  for _, control in ipairs(binding_controls()) do
    if groups[hs_ident(control_name(control))] then hide[#hide + 1] = hs_ident(control_name(control)) end
  end
  lines[11] = #hide > 0 and ("import Xent.Controls hiding (" .. table.concat(hide, ", ") .. ")") or "import Xent.Controls"
  for _, name in ipairs(order) do
    local group = groups[name]
    local cls = class_name(name)
    if mixed_form(group) then
      local family = cls:gsub("^Has", "") .. "V"
      add(lines, "", "class " .. cls .. " c where", "  type " .. family .. " c msg",
        "  " .. name .. " :: " .. family .. " c msg -> Attr c msg")
      for _, inst in ipairs(group) do
        local arg = inst.msg and "msg" or ("(" .. inst.vtype .. " -> msg)")
        add(lines, "", "instance " .. cls .. " " .. inst.tag .. " where",
          "  type " .. family .. " " .. inst.tag .. " msg = " .. arg,
          "  " .. name .. " " .. (inst.msg and "m" or "f") .. " = " .. inst.body)
      end
    elseif uniform(group) then
      local sig, head = method_sig(name, group[1], group[1].vtype)
      add(lines, "", "class " .. cls .. " c where", "  " .. sig, "  " .. head .. " = " .. group[1].body)
      for _, inst in ipairs(group) do add(lines, "", "instance " .. cls .. " " .. inst.tag) end
    else
      local family = cls:gsub("^Has", "") .. "V"
      local sig = method_sig(name, group[1], family .. " c")
      add(lines, "", "class " .. cls .. " c where", "  type " .. family .. " c", "  " .. sig)
      for _, inst in ipairs(group) do
        local _, head = method_sig(name, inst, "")
        add(lines, "", "instance " .. cls .. " " .. inst.tag .. " where",
          "  type " .. family .. " " .. inst.tag .. " = " .. (inst.vtype or "()"),
          "  " .. head .. " = " .. inst.body)
      end
    end
  end
  local virtual = {}
  for _, control in ipairs(catalog.public) do
    if virtualized(control) then virtual[#virtual + 1] = hs_tag(control) end
  end
  add(lines, "", "class HasVirtualItems c where",
    "  virtualItems :: P.Int -> (P.Int -> El msg) -> Attr c msg",
    "  virtualItems = items_")
  for _, tag in ipairs(virtual) do add(lines, "", "instance HasVirtualItems " .. tag) end
  add(lines, "", "class HasGroups c where",
    "  groups :: [P.Int] -> (P.Int -> El msg) -> Attr c msg",
    "  groups = groups_")
  for _, tag in ipairs(virtual) do add(lines, "", "instance HasGroups " .. tag) end
  add(lines, "")
  return join(lines), order
end

local function haskell_a11y()
  local lines = {
    "{-# LANGUAGE NoImplicitPrelude #-}",
    "",
    "module Xent.A11y where",
    "",
    "#include \"xtk/xtk.h\"",
    "",
    "import qualified Prelude as P",
    "import qualified Data.Text as T",
    "import Xent.Controls",
    "import Xent.Runtime (A11y, Value (..), XEnum (..), a11yField)",
  }
  for _, prop in ipairs(a11y_props()) do
    local vtype, value = hs_value(prop)
    local name = hs_ident(bind_name(prop))
    add(lines, "", name .. " :: " .. vtype .. " -> A11y", name .. " v = a11yField #{const " .. prop[2] .. "} (" .. value .. ")")
  end
  add(lines, "")
  return join(lines)
end

local hs_common = {
  "w", "h", "grow", "shrink", "gap", "p", "px", "py", "m", "mx", "my", "ml", "mt", "mr", "mb", "padding", "margin",
  "items", "justify", "wrap", "fill", "alignself", "fontsize", "fontweight", "fontfamily", "fg", "textwrap", "style",
  "icon", "enabled", "checked", "sel", "value", "tip", "a11y", "lang", "tabstop", "tabindex", "tabnav", "itemh", "virtualItems",
}

local function haskell_prelude(attr_names)
  local controls = {}
  for _, control in ipairs(binding_controls()) do controls[hs_ident(control_name(control))] = true end
  local have = {}
  for _, name in ipairs(attr_names) do have[name] = true end
  local twins = {}
  for _, name in ipairs(attr_names) do
    if controls[name] then twins[#twins + 1] = name end
  end
  local twin = {}
  for _, name in ipairs(twins) do twin[name] = true end
  local exported = {}
  for _, name in ipairs(attr_names) do
    if (name:match("^on%u") or name:match("^onBackrequested")) and not twin[name] then exported[#exported + 1] = name end
  end
  for _, name in ipairs(hs_common) do
    if have[name] and not twin[name] then exported[#exported + 1] = name end
  end
  local clash = {}
  local seen = {}
  local function mark(name)
    if hs_prelude[name] and not seen[name] then
      seen[name] = true
      clash[#clash + 1] = name
    end
  end
  for _, control in ipairs(binding_controls()) do mark(hs_ident(control_name(control))) end
  for _, name in ipairs(exported) do mark(name) end
  for _, name in ipairs({"key", "focus", "memo", "static", "region", "run"}) do mark(name) end
  table.sort(clash)
  local hidden = #clash > 0 and (" hiding (" .. table.concat(clash, ", ") .. ")") or ""
  local lines = {"module Xent.Prelude", "  ( module Prelude", "  , module Xent", "  , Text"}
  for _, name in ipairs(exported) do add(lines, "  , " .. name) end
  for _, name in ipairs(twins) do add(lines, "  , " .. name .. "'") end
  add(lines, "  ) where", "", "import Data.Text (Text)", "import Prelude" .. hidden, "import Xent")
  add(lines, "import Xent.Attr (" .. table.concat(exported, ", ") .. ")", "import qualified Xent.Attr as A")
  for _, name in ipairs(twins) do add(lines, "", name .. "' v = A." .. name .. " v") end
  add(lines, "")
  return join(lines)
end

local function haskell(out)
  io.writefile(path.join(out, "Controls.hsc"), haskell_controls())
  local attr, names = haskell_attr()
  io.writefile(path.join(out, "Attr.hsc"), attr)
  io.writefile(path.join(out, "A11y.hsc"), haskell_a11y())
  io.writefile(path.join(out, "Prelude.hs"), haskell_prelude(names))
end

local go_c_used = {}
local go_ctrl_used = {}

local function go_c(sym)
  go_c_used[sym] = true
  return "c" .. sym
end

local function go_ctrl_sym(token)
  local id = "XTK_CTRL_" .. token:upper()
  go_ctrl_used[id] = "flux_ctrl_" .. token
  return go_c(id)
end

local function go_ident(name)
  return camel(name)
end

local go_value = {
  bool = {"bool", "c.el.setBool(%s, v)"},
  i32 = {"int", "c.el.setI32(%s, int32(v))"},
  f32 = {"float32", "c.el.setF32(%s, v)"},
  f64 = {"float64", "c.el.setF64(%s, v)"},
  color = {"uint32", "c.el.setColor(%s, v)"},
  string = {"string", "c.el.setStr(%s, v)"},
  resource = {"uint64", "c.el.setResource(%s, v)"},
}

local go_owned = {
  bool = {"bool", "boolValue(v)"},
  i32 = {"int", "i32Value(int32(v))"},
  f32 = {"float32", "f32Value(v)"},
  f64 = {"float64", "f64Value(v)"},
  color = {"uint32", "colorValue(v)"},
  string = {"string", "strValue(v)"},
  resource = {"uint64", "resourceValue(v)"},
}

local function go_payload_map()
  return {
    bool = {"func(bool) Msg", "onBool"},
    i32 = {"func(int) Msg", "onI32"},
    f32 = {"func(float32) Msg", "onF32"},
    f64 = {"func(float64) Msg", "onF64"},
    string = {"func(string) Msg", "onStr"},
    query = {"func(string, int) Msg", "onQuery"},
    rating = {"func(float64, int) Msg", "onRating"},
    index_bool = {"func(int, bool) Msg", "onIndexBool"},
    range = {"func(float32, float32) Msg", "onRange"},
    scroll = {"func(ScrollPos) Msg", "onScroll"},
    move = {"func(int, int) Msg", "onMove"},
  }
end

local go_payload = go_payload_map()

local function go_struct(token)
  return camel(token) .. "El"
end

local function go_enum(c_name)
  local def = catalog.enums[c_name]
  local ename = enum_name(c_name)
  local lines = {"type " .. ename .. " uint32", "", "const ("}
  for _, member in ipairs(def.members) do
    add(lines, "\t" .. ename .. variant(member) .. " " .. ename .. " = " .. ename .. "(" .. go_c(def.prefix .. member) .. ")")
  end
  add(lines, ")")
  return join(lines)
end

local function go_event_fn(def)
  return camel((def.token:gsub("^on", "on_")))
end

local function go_method(lines, recv, typ, name, params, body)
  add(lines, "func (" .. recv .. " " .. typ .. ") " .. name .. "(" .. params .. ") " .. typ .. " {", "\t" .. body, "\treturn " .. recv, "}")
end

local function go_prop(lines, typ, prop)
  local name = go_ident(bind_name(prop))
  if prop.values then
    go_method(lines, "c", typ, name, "v " .. enum_name(prop.values), "c.el.setEnum(" .. go_c(prop[2]) .. ", uint32(v))")
    return
  end
  local spec = assert(go_value[prop[3]], prop[3])
  go_method(lines, "c", typ, name, "v " .. spec[1], string.format(spec[2], go_c(prop[2])))
end

local function go_event(lines, typ, def)
  if def.payload == "window" then return end
  local mname = go_event_fn(def)
  local eid = go_c(def.id)
  if def.payload == "key" then
    go_method(lines, "c", typ, mname, "f func(KeyEvent) Msg", "c.el.onKey(" .. eid .. ", f)")
    return
  end
  local payload = go_payload[def.payload]
  if not payload then
    go_method(lines, "c", typ, mname, "msg Msg", "c.el.onValue(" .. eid .. ", msg)")
    return
  end
  go_method(lines, "c", typ, mname, "f " .. payload[1], "c.el." .. payload[2] .. "(" .. eid .. ", f)")
end

local go_models = {
  strings = {{"Items", "items []string", "c.el.setModelStrings(items)"}},
  names = {{"Names", "names []string", "c.el.setModelStrings(names)"}},
  tabs = {{"Items", "items []TabItem", "c.el.setModelTabs(items)"}},
  tree = {{"Items", "items []TreeNode", "c.el.setModelTree(items)"}},
  selector = {{"Items", "items []SelectorItem", "c.el.setModelSelector(items)"}},
  nav = {
    {"Items", "items []NavItem", "c.el.setModelNavItems(items)"},
    {"WindowTitlebar", "v NavTitleBar", "c.el.setModelNavTitlebar(v)"},
    {"AppTitle", "v string", "c.el.setModelNavTitle(v)"},
  },
}

local function go_use(token)
  go_ctrl_used[token] = true
  return "use_" .. token .. "()"
end

local function go_extras_for(token)
  if token == "radiogroup" then
    return {
      {"Header", "text string",
        go_use("text") .. "\n\tt := newEl(" .. go_c("XTK_CTRL_TEXT") .. ")\n\tt.setStr(" .. go_c("XTK_PROP_TEXT") .. ", text)\n\tc.el.kid(t.id)"},
      {"Items", "items []string",
        "for _, label := range items {\n\t\t" .. go_use("radio") .. "\n\t\tr := newEl(" .. go_c("XTK_CTRL_RADIO") .. ")\n\t\tr.setStr(" .. go_c("XTK_PROP_TEXT") .. ", label)\n\t\tc.el.kid(r.id)\n\t}"},
    }
  end
  if token == "dropdown" or token == "split" or token == "togglesplit" then
    return {
      {"Menu", "items ...Child",
        go_use("menufly") .. "\n\tfly := newEl(" .. go_c("XTK_CTRL_MENUFLY") .. ")\n\tfor _, item := range items {\n\t\tif item != nil {\n\t\t\tfly.kid(item.asEl().id)\n\t\t}\n\t}\n\tc.el.kid(fly.id)"},
    }
  end
  return {}
end

local function go_primary(control)
  local primary = primary_prop(control)
  if not primary then return "", "" end
  return "text string", "\tc.el.setStr(" .. go_c(primary[2]) .. ", text)"
end

local function go_ctor(control, struct_name)
  local params, set = go_primary(control)
  local token = control.base_token or control.token
  local ctor_name = go_ident(control_name(control))
  local lines = {
    "func " .. ctor_name .. "(" .. params .. ") " .. struct_name .. " {",
    "\t" .. go_use(token),
    "\tc := " .. struct_name .. "{el: newEl(" .. go_c("XTK_CTRL_" .. token:upper()) .. ")}",
  }
  if set ~= "" then add(lines, set) end
  if control.stack then add(lines, "\tc.el.setEnum(" .. go_c(control.stack.prop) .. ", " .. go_c(control.stack.value) .. ")") end
  for _, p in ipairs(presets(control)) do
    local line = p.kind == "bool"
      and ("\tc.el.setBool(" .. go_c(p.id) .. ", " .. p.value .. ")")
      or ("\tc.el.setEnum(" .. go_c(p.id) .. ", " .. go_c(p.value) .. ")")
    add(lines, line)
  end
  add(lines, "\treturn c", "}")
  return join(lines)
end

local function go_control(control)
  local typ = go_struct(control.token)
  local lines = {
    "type " .. typ .. " struct { el El }",
    "",
    "func (c " .. typ .. ") asEl() El { return c.el }",
    "",
    go_ctor(control, typ),
  }
  go_method(lines, "c", typ, "Key", "key any", "c.el.key(hashAny(key))")
  go_method(lines, "c", typ, "Focus", "token any", "c.el.focus(hashAny(token))")
  go_method(lines, "c", typ, "Child", "kids ...Child", "c.el.attach(kids...)")
  go_method(lines, "c", typ, "Children", "kids ...Child", "c.el.attach(kids...)")
  go_method(lines, "c", typ, "Extend", "kids []Child", "c.el.attach(kids...)")
  for _, prop in ipairs(plain_props(control)) do go_prop(lines, typ, prop) end
  for _, s in ipairs(shorthands(control)) do
    local sets = {}
    for _, id in ipairs(s.props) do sets[#sets + 1] = "c.el.setF32(" .. go_c(id) .. ", v)" end
    go_method(lines, "c", typ, camel(s.name), "v float32", table.concat(sets, "\n\t"))
  end
  for _, q in ipairs(quads(control)) do
    local sets = {}
    for i, id in ipairs(q.props) do sets[#sets + 1] = "c.el.setF32(" .. go_c(id) .. ", " .. ({"l", "t", "r", "b"})[i] .. ")" end
    go_method(lines, "c", typ, camel(q.name), "l, t, r, b float32", table.concat(sets, "\n\t"))
  end
  if has_a11y(control) then go_method(lines, "c", typ, "A11y", "a A11y", "c.el.a11y(a)") end
  for _, def in ipairs(control_events(control)) do go_event(lines, typ, def) end
  if virtualized(control) then
    go_method(lines, "c", typ, "Items", "count int, item func(int) Child", "c.el.items(count, item)")
    go_method(lines, "c", typ, "Groups", "counts []int, header func(int) Child", "c.el.groups(counts, header)")
  end
  for _, m in ipairs(go_models[control.model] or {}) do go_method(lines, "c", typ, m[1], m[2], m[3]) end
  for _, m in ipairs(go_extras_for(control.token)) do go_method(lines, "c", typ, m[1], m[2], m[3]) end
  return join(lines)
end

local function go_a11y()
  local lines = {}
  for _, prop in ipairs(a11y_props()) do
    local name = go_ident(bind_name(prop))
    local pid = go_c(prop[2])
    if prop.values then
      add(lines, "func (a A11y) " .. name .. "(v " .. enum_name(prop.values) .. ") A11y {",
        "\treturn a.with(" .. pid .. ", enumValue(uint32(v)))", "}")
    else
      local spec = assert(go_owned[prop[3]], prop[3])
      add(lines, "func (a A11y) " .. name .. "(v " .. spec[1] .. ") A11y {",
        "\treturn a.with(" .. pid .. ", " .. spec[2] .. ")", "}")
    end
  end
  return join(lines)
end

local function go_cgo_file()
  local consts, tokens = {}, {}
  for sym in pairs(go_c_used) do consts[#consts + 1] = sym end
  for tok in pairs(go_ctrl_used) do tokens[#tokens + 1] = tok end
  table.sort(consts)
  table.sort(tokens)
  local lines = {
    "package xent",
    "",
    "/* #include \"shim.h\" */",
    "import \"C\"",
    "",
    "const (",
  }
  for _, sym in ipairs(consts) do add(lines, "\tc" .. sym .. " uint32 = uint32(C." .. sym .. ")") end
  add(lines, ")")
  for _, tok in ipairs(tokens) do
    add(lines, "", "func use_" .. tok .. "() { C.gx_use_module(&C.flux_ctrl_" .. tok .. ") }")
  end
  add(lines, "")
  return join(lines)
end

local function go_gen()
  go_c_used = {}
  go_ctrl_used = {}
  local chunks = {"package xent"}
  for _, name in ipairs(sorted_enums()) do add(chunks, "", go_enum(name)) end
  add(chunks, "", go_a11y())
  for _, control in ipairs(catalog.public) do add(chunks, "", go_control(control)) end
  for _, control in ipairs(stack_controls()) do add(chunks, "", go_ctor(control, go_struct(control.base_token))) end
  for _, control in ipairs(icon_controls()) do add(chunks, "", go_ctor(control, go_struct(control.base_token))) end
  add(chunks, "",
    "func Menusep() MenuitemEl {",
    "\t" .. go_use("menuitem"),
    "\treturn MenuitemEl{el: newEl(" .. go_c("XTK_CTRL_MENUITEM") .. ")}",
    "}")
  add(chunks, "")
  return join(chunks)
end

local function enum_types() return table.concat(sorted_enums(), "|") end

local backends = {rust = rust, zig = zig, go = go_gen, ["enum-types"] = enum_types}
local directory_backends = {cython = cython, haskell = haskell}

function main(lang, out)
  if directory_backends[lang] then
    directory_backends[lang](assert(out, "usage: xmake gen-bindings cython|haskell <directory>"))
    print("generated " .. lang .. " bindings for " .. #catalog.public .. " controls: " .. path.absolute(out))
    return
  end
  local backend = assert(backends[lang], "unknown binding language: " .. tostring(lang))
  local text = backend()
  if not out then
    io.write(text)
    return
  end
  io.writefile(out, text)
  if lang == "go" then
    io.writefile(path.join(path.directory(out), "controls_cgo.go"), go_cgo_file())
  end
  print("generated " .. lang .. " bindings for " .. #catalog.public .. " controls: " .. path.absolute(out))
end
