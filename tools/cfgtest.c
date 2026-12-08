#include "../src/enc.h"
#include "../src/util.h"
#include <stdio.h>
int main(void) {
	EncodeSettings s; es_defaults(&s);
	s.layout = CL_PA_71_LssRss_LsrRsr;
	s.use_lfe = true;
	strcpy(s.frame_rate, "23.976");
	s.use_dialnorm = true; s.dialnorm = -31;
	s.is_lossless = true;
	strcpy(s.save_name, "output");
	char *cfg = cfg_build(&s);
	fputs(cfg, stdout); free(cfg);
	return 0;
}
