/* A small PipeWire client: takes the pictures of another program's video stream, as a desktop sharing server does, and counts them.
 * cc -O2 -Wall -o frames frames.c $(pkg-config --cflags --libs libpipewire-0.3);  frames [SECONDS [NODE]] */
#include <stdio.h>
#include <stdlib.h>
#include <spa/param/video/format-utils.h>
#include <spa/debug/types.h>
#include <spa/param/video/type-info.h>
#include <pipewire/pipewire.h>

struct data { struct pw_main_loop *loop; struct pw_stream *stream; struct spa_video_info_raw info; int n, changed; uint32_t last; struct timespec first, end; };

static void state(void *p, enum pw_stream_state old, enum pw_stream_state now, const char *error) {
	(void)p; printf("%s -> %s%s%s\n", pw_stream_state_as_string(old), pw_stream_state_as_string(now), error ? ": " : "", error ? error : "");
}
static void param(void *p, uint32_t id, const struct spa_pod *pod) {
	struct data *d = p;
	if (!pod || id != SPA_PARAM_Format || spa_format_video_raw_parse(pod, &d->info) < 0) return;
	printf("format: %s %ux%u\n", spa_debug_type_find_name(spa_type_video_format, d->info.format), d->info.size.width, d->info.size.height);
}
static void process(void *p) {
	struct data *d = p;
	struct pw_buffer *b = pw_stream_dequeue_buffer(d->stream);
	if (!b) return;
	struct spa_data *s = &b->buffer->datas[0];
	if (s->data && s->chunk->size) {
		uint32_t sum = 0;
		for (uint32_t i = 0; i + 4 <= s->chunk->size; i += 4) sum = sum * 31 + *(uint32_t *)((char *)s->data + s->chunk->offset + i);
		if (!d->n) { clock_gettime(CLOCK_MONOTONIC, &d->first); printf("first picture: %u bytes, stride %d, memory type %u\n", s->chunk->size, s->chunk->stride, s->type); }
		clock_gettime(CLOCK_MONOTONIC, &d->end);
		d->n++; d->changed += sum != d->last; d->last = sum;
	}
	pw_stream_queue_buffer(d->stream, b);
}
static const struct pw_stream_events events = { PW_VERSION_STREAM_EVENTS, .state_changed = state, .param_changed = param, .process = process };
static void stop(void *p, uint64_t n) { (void)n; pw_main_loop_quit(((struct data *)p)->loop); }

int main(int argc, char **argv) {
	struct data d = { 0 };
	uint8_t room[1024];
	struct spa_pod_builder b = SPA_POD_BUILDER_INIT(room, sizeof room);
	const struct spa_pod *params[1];
	setvbuf(stdout, NULL, _IOLBF, 0);
	pw_init(&argc, &argv);
	d.loop = pw_main_loop_new(NULL);
	d.stream = pw_stream_new_simple(pw_main_loop_get_loop(d.loop), "frames", pw_properties_new(PW_KEY_MEDIA_TYPE, "Video", PW_KEY_MEDIA_CATEGORY,
		"Capture", PW_KEY_MEDIA_ROLE, "Screen", argc > 2 ? PW_KEY_TARGET_OBJECT : NULL, argc > 2 ? argv[2] : NULL, NULL), &events, &d);
	params[0] = spa_pod_builder_add_object(&b, SPA_TYPE_OBJECT_Format, SPA_PARAM_EnumFormat,
		SPA_FORMAT_mediaType, SPA_POD_Id(SPA_MEDIA_TYPE_video), SPA_FORMAT_mediaSubtype, SPA_POD_Id(SPA_MEDIA_SUBTYPE_raw),
		SPA_FORMAT_VIDEO_format, SPA_POD_CHOICE_ENUM_Id(4, SPA_VIDEO_FORMAT_BGRx, SPA_VIDEO_FORMAT_BGRx, SPA_VIDEO_FORMAT_BGRA, SPA_VIDEO_FORMAT_RGB),
		SPA_FORMAT_VIDEO_size, SPA_POD_CHOICE_RANGE_Rectangle(&SPA_RECTANGLE(1280, 800), &SPA_RECTANGLE(1, 1), &SPA_RECTANGLE(8192, 8192)),
		SPA_FORMAT_VIDEO_framerate, SPA_POD_CHOICE_RANGE_Fraction(&SPA_FRACTION(25, 1), &SPA_FRACTION(0, 1), &SPA_FRACTION(240, 1)));
	pw_stream_connect(d.stream, PW_DIRECTION_INPUT, PW_ID_ANY, PW_STREAM_FLAG_AUTOCONNECT | PW_STREAM_FLAG_MAP_BUFFERS, params, 1);
	struct spa_source *timer = pw_loop_add_timer(pw_main_loop_get_loop(d.loop), stop, &d);
	pw_loop_update_timer(pw_main_loop_get_loop(d.loop), timer, &(struct timespec){ .tv_sec = argc > 1 ? atoi(argv[1]) : 5 }, NULL, false);
	pw_main_loop_run(d.loop);
	double s = (double)(d.end.tv_sec - d.first.tv_sec) + (double)(d.end.tv_nsec - d.first.tv_nsec) / 1e9;
	printf("%d pictures, %d of them new, %.1f a second\n", d.n, d.changed, s > 0 ? (d.n - 1) / s : 0);
	pw_stream_destroy(d.stream); pw_main_loop_destroy(d.loop); pw_deinit();
	return d.n ? 0 : 1;
}
