#include <errno.h>
#include <stdlib.h>
#include "apk_serialize.h"
#include "apk_io.h"

const struct apk_serializer_ops *apk_serializer_lookup(const char *format, const struct apk_serializer_ops *def)
{
	if (strcmp(format, "json") == 0) return &apk_serializer_json;
	if (strcmp(format, "yaml") == 0) return &apk_serializer_yaml;
	if (strcmp(format, "default") == 0) return def;
	return ERR_PTR(-EINVAL);
}

struct apk_serializer *_apk_serializer_init(const struct apk_serializer_ops *ops, struct apk_ostream *os, void *ctx)
{
	int r = -ENOMEM;

	if (IS_ERR(os)) return ERR_CAST(os);
	if (!ctx) {
		ctx = malloc(ops->context_size);
		if (!ctx) goto fail;
	}
	memset(ctx, 0, ops->context_size);

	*(struct apk_serializer *)ctx = (struct apk_serializer) {
		.ops = ops,
		.os = os,
	};
	if (ops->init) {
		r = ops->init(ctx);
		if (r < 0) goto fail;
	}
	return ctx;
fail:
	apk_ostream_close_error(os, r);
	return ERR_PTR(r);
}

// common double quote style used by yaml and json
void apk_ser_write_double_quoted(struct apk_serializer *ser, apk_blob_t val)
{
	int done = 0;

	apk_ostream_write_blob(ser->os, APK_BLOB_STRLIT("\""));
	for (int i = 0; i < val.len; i++) {
		char esc[7] = "\\ "; // "\uXXXX"
		unsigned char ch = val.ptr[i];
		switch (ch) {
		case '"': esc[1] = '"'; break;
		case '\n': esc[1] = 'n'; break;
		case '\t': esc[1] = 't'; break;
		case '\\': esc[1] = '\\'; break;
		default:
			if (ch > '\x1f' && ch != '\x7f') continue;
			// FIXME yaml doesn't want C1 control characters (U+0080-U+009F)
			if (apk_fmt(esc, sizeof(esc), "\\u%.4X", (unsigned)ch) < 0)
				esc[0] = '\0';
		}
		if (i != done) apk_ostream_write(ser->os, &val.ptr[done], i - done);
		apk_ostream_write(ser->os, esc, strlen(esc));
		done = i+1;
	}
	if (done < val.len) apk_ostream_write(ser->os, &val.ptr[done], val.len - done);
	apk_ostream_write_blob(ser->os, APK_BLOB_STRLIT("\""));
}

void apk_serializer_cleanup(struct apk_serializer *ser)
{
	if (!ser) return;
	if (ser->os) apk_ostream_close(ser->os);
	if (ser->ops->cleanup) ser->ops->cleanup(ser);
	if (ser->ops->context_size >= 1024) free(ser);
}
