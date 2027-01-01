# make; make install PREFIX=/usr/local; make check; make control (the same test on Linux's own calls)
# The name is the one of the BSDs' library (epoll-shim), so that Wayland and others find it the way they do there.
PREFIX = /usr/local
CFLAGS = -O2 -g -Wall -Wextra
libepoll-shim.so.0: eventfds.c $(wildcard sys/*.h)
	$(CC) $(CFLAGS) -I. -fPIC -shared -Wl,-soname,$@ -o $@ $< -pthread
	ln -sf $@ libepoll-shim.so
test-ours: test.c libepoll-shim.so.0
	$(CC) $(CFLAGS) -Wno-unused-result -DOURS -I. -o $@ test.c -L. -lepoll-shim -Wl,-rpath,$(CURDIR) -pthread
test-linux: test.c
	$(CC) $(CFLAGS) -Wno-unused-result -o $@ test.c -pthread
check: test-ours
	./test-ours
control: test-linux
	./test-linux
install: libepoll-shim.so.0
	install -d $(DESTDIR)$(PREFIX)/lib/pkgconfig $(DESTDIR)$(PREFIX)/include/libepoll-shim/sys
	install -m 644 sys/*.h $(DESTDIR)$(PREFIX)/include/libepoll-shim/sys
	install libepoll-shim.so.0 $(DESTDIR)$(PREFIX)/lib
	ln -sf libepoll-shim.so.0 $(DESTDIR)$(PREFIX)/lib/libepoll-shim.so
	sed 's|@PREFIX@|$(PREFIX)|' epoll-shim.pc.in > $(DESTDIR)$(PREFIX)/lib/pkgconfig/epoll-shim.pc
.PHONY: check control install
