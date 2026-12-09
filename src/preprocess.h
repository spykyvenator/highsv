#ifndef PREPROCESS_H
#define PREPROCESS_H
#include <gio/gio.h>
#include "./parse/bison/errhandle.h"
void preProcessString(const char *s, GOutputStream *g_stream, errHandle *err);
#endif
