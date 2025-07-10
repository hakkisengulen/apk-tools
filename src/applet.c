/* help.c - Alpine Package Keeper (APK)
 *
 * Copyright (C) 2020 Timo Teräs <timo.teras@iki.fi>
 * All rights reserved.
 *
 * SPDX-License-Identifier: GPL-2.0-only
 */

#include <zlib.h>
#include "apk_applet.h"
#include "apk_print.h"
#include "help.h"

static LIST_HEAD(apk_applet_list);

#define apk_applet_foreach(iter) list_for_each_entry(iter, &apk_applet_list, node)

extern int apk_argc;
extern char **apk_argv;
char *apk_invocation = NULL;

void apk_applet_register(struct apk_applet *applet)
{
	list_init(&applet->node);
	list_add_tail(&applet->node, &apk_applet_list);
}

struct apk_applet *apk_applet_find(const char *name)
{
	struct apk_applet *a;

	apk_applet_foreach(a) {
		if (strcmp(name, a->name) == 0)
			return a;
	}
	return NULL;
}

#ifndef NO_HELP
static inline int is_group(struct apk_applet *applet, const char *topic)
{
	if (!applet) return strcmp(topic, "APK") == 0;
	if (strcmp(topic, applet->name) == 0) return 1;
	if (strcmp(topic, "GLOBAL") == 0) return 1;
	if (applet->optgroup_generation && strcmp(topic, "GENERATION") == 0) return 1;
	if (applet->optgroup_commit && strcmp(topic, "COMMIT") == 0) return 1;
	if (applet->optgroup_query && strcmp(topic, "QUERY") == 0) return 1;
	return 0;
}
#endif

void apk_applet_help(struct apk_applet *applet, struct apk_out *out)
{
#ifndef NO_HELP
#ifdef COMPRESSED_HELP
	unsigned char buf[payload_help_size];
#endif
	const char *ptr = (const char *) payload_help, *base = ptr, *msg;
	unsigned long len = payload_help_size;
	int num = 0;

#ifdef COMPRESSED_HELP
	uncompress(buf, &len, payload_help, sizeof payload_help);
	ptr = base = (const char *) buf;
	len = sizeof buf;
#endif
	for (; *ptr && ptr < &base[len]; ptr = msg + strlen(msg) + 1) {
		msg = ptr + strlen(ptr) + 1;
		if (is_group(applet, ptr)) {
			fputc('\n', stdout);
			fwrite(msg, strlen(msg), 1, stdout);
			num++;
		}
	}
	if (num == 0) apk_err(out, "Help not found");
#else
	fputc('\n', stdout);
	apk_err(out, "This apk-tools has been built without help");
#endif
}

char *get_apk_invocation() {
	const size_t num_spaces = apk_argc - 1;
	size_t invocation_len;
	size_t argc_lengths[apk_argc];
	char *result, *cursor;

	if (apk_invocation != NULL) {
		return apk_invocation;
	}

	if (apk_argc < 1) {
		apk_invocation = malloc(1);
		apk_invocation[0] = '\0';
		return apk_invocation;
	}

	invocation_len = num_spaces;
	for (size_t i = 0; i < apk_argc; i++) {
		const size_t arg_len = strlen(apk_argv[i]);
		invocation_len += arg_len;
		argc_lengths[i] = arg_len;
	}

	result = malloc(invocation_len + 1);
	cursor = result;
	*cursor = '\0';

	for (size_t i = 0; i < apk_argc; i++) {
		// Add a space before each word, except for the first one
		if (i > 0) {
			*cursor = ' ';
			*(++cursor) = '\0';
		}

		strcat(cursor, apk_argv[i]);
		cursor += argc_lengths[i];
	}

	apk_invocation = result;
	return apk_invocation;
}
