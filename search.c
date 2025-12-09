#define _GNU_SOURCE
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "account.h"

ACCOUNT_T *accounts = NULL;
size_t num_accounts = 0;

ACCOUNT_T* parser(char*, size_t*);
int namecompar(const void*, const void*);

/*
*   TODO:
*   1. Unpack binary into array of ACCOUNT_T
*   1a. 1 byte for name length
*   1b. name_len bytes for name
*   1c. ssize_t funds (stored in num of pennies)
*   1d. unsigned long acctnum
*   2. Sort accounts by name (qsort ofc)
*   3. Take input text as either file or user input to search with bsearch
*   4. Terminate on EOF (or CTRL+D/CTRL+C) NOTE: CTRL+D === EOF
*/

int main(int argc, char *argv[]) {
	// Ensure proper usage
	if(argc != 2) {
		fprintf(stderr, "Usage: %s <binary.bin>\n", argv[0]);
		return 1;
	}

	// Create the array
	accounts = parser(argv[1], &num_accounts);
	if(accounts == NULL) {
		// TODO: Add proper error printing here.
		return -1;
	}

	// Sort the array
	qsort(accounts, num_accounts, sizeof(ACCOUNT_T), namecompar);

	// Take input
	char *input = NULL;
	size_t input_len = 0;
	ssize_t input_read = 0;
	while(true) {
		// Are we using the terminal or piped input?
		int terminal = isatty(0);

		// If we are using terminal, we want a cursor
		if(terminal == 1) {
			printf(">> ");
		}

		input_read = getline(&input, &input_len, stdin);
		if(input_read == -1) break; // EOF
		// if(input_read == 0) continue; // No empty inputs please.

		input[input_read - 1] = '\0'; // Null terminate input to act as string

		

		// If piped input, echo line
		if(terminal == 0) printf(">> %s\n", input);

		// For formatting purposes.
		printf("----------------------------------------\n");

		ACCOUNT_T key = { .name = input, .funds = 0, .acctnum = 0 };
		ACCOUNT_T *found = bsearch(&key, accounts, num_accounts, sizeof(ACCOUNT_T), namecompar);
		if(found == NULL) {
			printf("X! account name '%s' not found!\n", input);
			continue;
		}

		size_t dollars = found->funds / 100;
		size_t cents = found->funds % 100;

		// Print found account.
		printf("Name: %s\nAvailable Funds: $%zu.%02zu\n#: %lu\n", found->name, dollars, cents, found->acctnum);
	}

	free(input);

	for(size_t i = 0; i < num_accounts; i++) free(accounts[i].name);
	free(accounts);
	return EXIT_SUCCESS;
}

int namecompar(const void *a, const void *b) {
	const ACCOUNT_T *ea = a;
	const ACCOUNT_T *eb = b;
	return strcmp(ea->name, eb->name);
}

// Reads a binary file and returns a malloc'd array of
// ACCOUNT_T. Also sets arr_len to total elements created.
// Returns NULL if file not found or errors encountered.
ACCOUNT_T* parser(char *bin_file_name, size_t *arr_len) {
	FILE *bin = fopen(bin_file_name, "rb");
	if(bin == NULL) return NULL;

	*arr_len = 0;
	ACCOUNT_T *arr = NULL;
	uint8_t name_len_byte; // We will only read 1 byte and then cast to size_t later.
	
	// Will try to read the length of the name of the next field.
	// If we have reached EOF, there should be nothing there to read, so
	// we are done.
	while(fread(&name_len_byte, sizeof(name_len_byte), 1, bin) == 1) {
		size_t name_len = (size_t)name_len_byte;
		// Resize array
		arr = realloc(arr, sizeof(ACCOUNT_T) * (*arr_len + 1));

		// Set fields of new account
		arr[*arr_len].name = malloc(name_len + 1);
		fread(arr[*arr_len].name, 1, name_len, bin);
		arr[*arr_len].name[name_len] = '\0';

		fread(&arr[*arr_len].funds, 1, sizeof(ssize_t), bin);

		fread(&arr[*arr_len].acctnum, 1, sizeof(unsigned long), bin);
		
		(*arr_len)++;
	}

	fclose(bin);
	return arr;
}