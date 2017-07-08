/*
 * sparse ptrlist abuse
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <assert.h>

#include "lib.h"
#include "symbol.h"
#include "expression.h"
#include "linearize.h"
#include "flow.h"
#include "storage.h"
#include "target.h"



int main(int argc, char **argv)
{
	struct string_list *filelist = NULL;
	struct symbol_list *syms = NULL;
	struct symbol *sym = (struct symbol *)0x10;
	unsigned long sum = 0;

	sparse_initialize(argc, argv, &filelist);
	for (int i= 0; i < 10000; i++, sym++)
		add_symbol(&syms, sym);

	for (int i= 0; i < 100; i++) {
		for (int j= 0; j < 10000; j++) {
			FOR_EACH_PTR(syms, sym) {
				if ((unsigned long) sym & 0x1000)
					sum ++;
			} END_FOR_EACH_PTR(sym);
		}
	}
	printf("sum %ld\n", sum);
	return 0;
}
