#pragma once
#include "enc.h"

typedef enum SpeakerRole {
	SR_L, SR_R, SR_C, SR_LFE, SR_Lt, SR_Rt, SR_SideL, SR_SideR, SR_BackL, SR_BackR, SR_BackC,
	SR_WideL, SR_WideR, SR_HeightL, SR_HeightR, SR_HeightSideL, SR_HeightSideR, SR_Top, SR_HeightC, SR_COUNT
} SpeakerRole;

typedef struct ChannelMatch {
	SpeakerRole role;
	char        token[64];
	char        stem[512];
} ChannelMatch;

#define MAX_ITEMS 16
typedef struct ImportItem {
	ChannelMatch match;
	char        *path; /* 持有 */
} ImportItem;

typedef struct ChannelAssignment {
	int         layout;
	char        label[12][8];
	const char *path[12]; /* 借用 items 的路径 */
	int         nlabel;
	const char *unassigned[MAX_ITEMS];
	int         nunassigned;
	bool        perfect;
} ChannelAssignment;

bool  rec_detect(const char *path, ChannelMatch *out);
int   rec_find_siblings(const char *path, ImportItem *out, int cap); /* 含自身；path 由调用方 free */
void  rec_assign(const ImportItem *items, int n, int current, bool auto_layout, ChannelAssignment *out);
bool  rec_suggest_layout_for_roles(const SpeakerRole *roles, int n, int current, int *layout_out);
int   rec_roles_from_mask(uint32_t mask, int channels, SpeakerRole *out, int cap);
void  rec_describe_aliases(const char *label, char *buf, size_t cap);
