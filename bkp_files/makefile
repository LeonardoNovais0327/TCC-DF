all: tempo

tempo: tempo.o smpl.o rand.o
	$(LINK.c) -o $@ -Bstatic tempo.o smpl.o rand.o -lm
	
vring: vring.o smpl.o rand.o
	$(LINK.c) -o $@ -Bstatic vring.o smpl.o rand.o -lm

vcube: vcube.o smpl.o rand.o cis.o
	$(LINK.c) -o $@ -Bstatic vcube.o smpl.o rand.o cis.o -lm
	
df: df.o smpl.o rand.o
	$(LINK.c) -o $@ -Bstatic df.o smpl.o rand.o -lm

smpl.o: smpl.c smpl.h
	$(COMPILE.c)  -g smpl.c

tempo.o: tempo.c smpl.h
	$(COMPILE.c) -g  tempo.c

vring.o: vring.c vring.h smpl.h
	$(COMPILE.c) -g  vring.c

vcube.o: vcube.c vcube.h smpl.h node_set.h
	$(COMPILE.c) -g  vcube.c
	
df.o: df.c df.h smpl.h
	$(COMPILE.c) -g  df.c

cis.o: cis.c node_set.h
	$(COMPILE.c) -g  cis.c

rand.o: rand.c
	$(COMPILE.c) -g rand.c

hipercubo:
	gcc hipercubo.c -o hipercubo

cisj:
	gcc cisj.c -o cisj
	
clean:
	$(RM) *.o tempo relat saida