CC     = gcc
TARGET = rngen
SRCS   = main.c resources.c gtk/gtk.c
CFLAGS = `pkg-config --cflags gtk4`
LIBS   = `pkg-config --libs gtk4` -lcanberra

$(TARGET): resources.c $(SRCS)
	$(CC) $(SRCS) -o $(TARGET) $(CFLAGS) $(LIBS)

resources.c:
	glib-compile-resources .gresource.xml --target=resources.c --generate-source

clean:
	rm -f $(TARGET) resources.c
