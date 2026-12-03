CC = cc
CFLAGS = -O2 -std=c99 -Wall -Wextra -Wpedantic
PYTHON = python3
PREFIX = /usr/local
DESTDIR =
UNAME_S := $(shell uname -s)
ifeq ($(UNAME_S),Darwin)
RUNTIME_LDFLAGS = -Wl,-no_adhoc_codesign
endif

.PHONY: all test install uninstall clean
all: pcc
build-make/runtime: src/runtime.c
	mkdir -p build-make
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) $(RUNTIME_LDFLAGS) -o $@ $< $(LDLIBS)
build-make/runtime_image.h: build-make/runtime tools/embed.py
	$(PYTHON) tools/embed.py $< $@
pcc: src/pcc.c build-make/runtime_image.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -Ibuild-make $(LDFLAGS) -o $@ $< $(LDLIBS)
test: pcc
	$(PYTHON) tests/test_cli.py ./pcc
install: pcc
	install -d "$(DESTDIR)$(PREFIX)/bin" "$(DESTDIR)$(PREFIX)/share/man/man1"
	install -m 755 pcc "$(DESTDIR)$(PREFIX)/bin/pcc"
	install -m 644 man/pcc.1 "$(DESTDIR)$(PREFIX)/share/man/man1/pcc.1"
uninstall:
	rm -f "$(DESTDIR)$(PREFIX)/bin/pcc" "$(DESTDIR)$(PREFIX)/share/man/man1/pcc.1"
clean:
	rm -f pcc build-make/runtime build-make/runtime_image.h
