#ifndef SCENES_H
#define SCENES_H
typedef struct { const char *name, *group; void (*fn)(int); int arg; } scene_t;
extern const scene_t SCENES[]; extern const int NSCENES;
#endif
