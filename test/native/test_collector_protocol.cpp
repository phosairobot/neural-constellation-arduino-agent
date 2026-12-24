#include "SerialProtocol.h"
#include <assert.h>
#include <stdio.h>
int main(int argc,char** argv) {
 assert(argc==2); ConstellationEngine scene;scene.begin();EventEngine engine(scene);SerialProtocol protocol(engine);
 FILE* file=fopen(argv[1],"rb");assert(file);int c;while((c=fgetc(file))!=EOF)protocol.feedByte(c);fclose(file);
 printf("Collector wire: %lu accepted, %lu lines, %lu invalid, %lu EventEngine rejected\n",(unsigned long)protocol.stats().validEvents,(unsigned long)protocol.stats().receivedLines,(unsigned long)protocol.stats().invalidEvents,(unsigned long)protocol.stats().eventEngineRejected);
 assert(protocol.stats().validEvents==protocol.stats().receivedLines);assert(protocol.stats().invalidEvents==0);assert(engine.sessionCount()==0);
}
