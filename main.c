#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "include/cli.h"

void print_help();

int main(int argc, char **argv) {
    if (argc < 2) {
        return repl_run();
    }
    if (!strcmp(argv[1], "--cli")) {
        return repl_run();
    }
	if (!strcmp(argv[1], "--help")) {
		print_help();
		return EXIT_SUCCESS;
	}
	if (!strcmp(argv[1], "--version")) {
		printf("myproject 1.0.0\n");
		return EXIT_SUCCESS;
	}

	fprintf(stderr, "Unknown argument: %s\n", argv[1]);
	return EXIT_FAILURE;
}

void print_help() {
	printf("Usage: myproject [OPTION]\n"
			"\n"
			"Options:\n"
			"  --cli       Launch REPL interface\n"
			"  --tui       Launch terminal user interface\n"
			"  --help      Display this help message\n"
			"  --version   Display version information\n");
}


//for (int i = 0; i <= rpn.top; ++i) {
//	if (rpn.data[i].type == TYPE_NUM) {
//		printf("%f\n", rpn.data[i].value.num);
//	}
//	else {
//		printf("%c\n", rpn.data[i].value.chr);
//	}
//}
