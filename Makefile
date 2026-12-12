TARGET   := build/shatter
CC       := aarch64-linux-gnu-gcc
CFLAGS   := -Wall -Wextra -O2
LIBFLAGS := -fPIC -shared -O2
LIB_DIR  := build/lib

SRCS := $(shell find src -name '*.c')
OBJS := $(patsubst src/%.c,build/obj/%.o,$(SRCS))
LIBS := $(LIB_DIR)/my_libc.so.6 \
        $(LIB_DIR)/my_libm.so.6 \
        $(LIB_DIR)/my_libX11.so.6 \
        $(LIB_DIR)/my_libGL.so.1 \
        $(LIB_DIR)/my_libGL.so \
        $(LIB_DIR)/my_libpthread.so.0 \
        $(LIB_DIR)/my_libpng16.so.16 \
        $(LIB_DIR)/my_libjpeg.so.8

$(TARGET): $(OBJS) | $(LIB_DIR)
	$(CC) $(OBJS) -o $@

build/obj/%.o: src/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf build
	
$(LIB_DIR):
	mkdir -p $@

$(LIB_DIR)/my_libc.so.6: wrappers/my_libc.c
	$(CC) $(LIBFLAGS) $< -o $@

$(LIB_DIR)/my_libm.so.6: wrappers/my_libm.c
	$(CC) $(LIBFLAGS) $< -o $@ -lm

$(LIB_DIR)/my_libX11.so.6: wrappers/my_libX11.c
	$(CC) $(LIBFLAGS) $< -o $@ -lX11

$(LIB_DIR)/my_libGL.so.1: wrappers/my_libGL.c
	$(CC) $(LIBFLAGS) $< -o $@ -lGL

$(LIB_DIR)/my_libGL.so: $(LIB_DIR)/my_libGL.so.1
	ln -sf my_libGL.so.1 $@

$(LIB_DIR)/my_libpthread.so.0: wrappers/my_libpthread.c
	$(CC) $(LIBFLAGS) $< -o $@ -lpthread

$(LIB_DIR)/my_libpng16.so.16: wrappers/my_libpng16.c
	$(CC) $(LIBFLAGS) $< -o $@ -lpng

$(LIB_DIR)/my_libjpeg.so.8: wrappers/my_libjpeg.c
	$(CC) $(LIBFLAGS) $< -o $@ -ljpeg

.PHONY: clean
