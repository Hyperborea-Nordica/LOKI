/*
 *  loki89cli.c - Simple Windows CLI for LOKI89 (ECB with PKCS#7 padding)
 *
 *  Usage:
 *    loki89.exe -e|-d -k <16-hex-bytes> [-i infile] [-o outfile]
 *  Examples:
 *    loki89.exe -e -k 00112233445566778899aabbccddeeff -i in.bin -o out.bin
 *    loki89.exe -d -k 00112233445566778899aabbccddeeff -i out.bin -o dec.bin
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "loki.h"

#define MODE_ENCRYPT 1
#define MODE_DECRYPT 2

static int parse_hex_key(const char *hex, char key[LOKIBLK]);
static void ecb_encrypt_stream(FILE *fin, FILE *fout);
static int ecb_decrypt_stream(FILE *fin, FILE *fout);

static int mode = 0;
static char key_bytes[LOKIBLK];

static void
usage(void)
{
	fprintf(stderr,
		"Usage: loki89.exe -e|-d -k <16hex> [-i infile] [-o outfile]\n");
}

int
main(int argc, char **argv)
{
	FILE *fin = stdin;
	FILE *fout = stdout;
	const char *inpath = NULL;
	const char *outpath = NULL;
	int i;

	for (i = 1; i < argc; i++) {
		if (strcmp(argv[i], "-e") == 0) {
			mode = MODE_ENCRYPT;
			continue;
		}
		if (strcmp(argv[i], "-d") == 0) {
			mode = MODE_DECRYPT;
			continue;
		}
		if (strcmp(argv[i], "-k") == 0 && i + 1 < argc) {
			if (parse_hex_key(argv[++i], key_bytes) != 0) {
				fprintf(stderr, "Invalid hex key. Provide 16 hex chars.\n");
				return 2;
			}
			continue;
		}
		if (strcmp(argv[i], "-i") == 0 && i + 1 < argc) {
			inpath = argv[++i];
			continue;
		}
		if (strcmp(argv[i], "-o") == 0 && i + 1 < argc) {
			outpath = argv[++i];
			continue;
		}
		usage();
		return 2;
	}

	if (mode == 0) {
		usage();
		return 2;
	}
	if (parse_hex_key == NULL) {
		return 2;
	}
	if (inpath && (fin = fopen(inpath, "rb")) == NULL) {
		perror(inpath);
		return 1;
	}
	if (outpath && (fout = fopen(outpath, "wb")) == NULL) {
		perror(outpath);
		if (fin && fin != stdin) fclose(fin);
		return 1;
	}

	setlokikey(key_bytes);

	if (mode == MODE_ENCRYPT) {
		ecb_encrypt_stream(fin, fout);
	} else {
		int rc = ecb_decrypt_stream(fin, fout);
		if (rc != 0) {
			fprintf(stderr, "Decryption failed: bad padding or input length.\n");
			if (fin && fin != stdin) fclose(fin);
			if (fout && fout != stdout) fclose(fout);
			return rc;
		}
	}

	if (fin && fin != stdin) fclose(fin);
	if (fout && fout != stdout) fclose(fout);
	return 0;
}

static int
parse_hex_key(const char *hex, char key[LOKIBLK])
{
	int i;
	if (hex == NULL) return -1;
	if ((int)strlen(hex) != LOKIBLK * 2) return -1;
	for (i = 0; i < LOKIBLK; i++) {
		unsigned int byte;
		if (sscanf(hex + (i * 2), "%2x", &byte) != 1) return -1;
		key[i] = (char)(byte & 0xFF);
	}
	return 0;
}

static void
ecb_encrypt_stream(FILE *fin, FILE *fout)
{
	unsigned char buf[LOKIBLK];
	size_t n;

	for (;;) {
		n = fread(buf, 1, LOKIBLK, fin);
		if (n == LOKIBLK) {
			enloki((char *)buf);
			fwrite(buf, 1, LOKIBLK, fout);
			continue;
		}
		if (n == 0) {
			/* input is exact multiple -> add full padding block */
			unsigned char pad[LOKIBLK];
			int p = LOKIBLK;
			int j;
			for (j = 0; j < LOKIBLK; j++) pad[j] = (unsigned char)p;
			enloki((char *)pad);
			fwrite(pad, 1, LOKIBLK, fout);
			break;
		}
		/* last partial block -> pad */
		{
			int p = (int)(LOKIBLK - n);
			int j;
			for (j = 0; j < p; j++) buf[n + j] = (unsigned char)p;
			enloki((char *)buf);
			fwrite(buf, 1, LOKIBLK, fout);
			break;
		}
	}
}

static int
ecb_decrypt_stream(FILE *fin, FILE *fout)
{
	unsigned char prev[LOKIBLK];
	unsigned char cur[LOKIBLK];
	size_t n;
	int has_prev = 0;

	for (;;) {
		n = fread(cur, 1, LOKIBLK, fin);
		if (n == 0) break;
		if (n != LOKIBLK) return 2; /* not multiple of block size */
		if (has_prev) {
			deloki((char *)prev);
			fwrite(prev, 1, LOKIBLK, fout);
		}
		memcpy(prev, cur, LOKIBLK);
		has_prev = 1;
	}

	if (!has_prev) return 2; /* empty input */

	/* decrypt and remove padding from last block */
	deloki((char *)prev);
	{
		int p = prev[LOKIBLK - 1];
		int j;
		if (p <= 0 || p > LOKIBLK) return 2;
		for (j = 0; j < p; j++) {
			if (prev[LOKIBLK - 1 - j] != (unsigned char)p) return 2;
		}
		fwrite(prev, 1, LOKIBLK - p, fout);
	}
	return 0;
}


