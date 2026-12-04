all: libimpl1.so libimpl2.so prog1 prog2

libimpl1.so: impl1.c
	gcc -fPIC -shared impl1.c -o libimpl1.so -lm

libimpl2.so: impl2.c
	gcc -fPIC -shared impl2.c -o libimpl2.so -lm

prog1: prog1.c libimpl1.so
	gcc prog1.c -L. -limpl1 -Wl,-rpath,. -lm -o prog1

prog2: prog2.c
	gcc prog2.c -ldl -o prog2

clean:
	rm -f *.so prog1 prog2