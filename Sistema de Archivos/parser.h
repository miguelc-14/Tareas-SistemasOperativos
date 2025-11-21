#ifndef PARSER_H
#define PARSER_H

#include "fs.h"

#define PARSER_LINE_MAX 1024

int parser_process_line(const char *line);

int parser_run_script(const char *filename);

#endif /* PARSER_H */
