all:
	gcc -o shwr shwr.c -lX11 -I/usr/include/freetype2 -lXft

install: all
	rm /usr/bin/shwr || true
	ln ./shwr /usr/bin/shwr

clean:
	rm shwr || true
	rm /usr/bin/shwr

