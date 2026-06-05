/*
 * Author : sai
 * Date   : 13/10/25
 * File   : inverted_index.h
 *
 * Project : InvertedSearch — Multi-Document Text Indexing & Query Retrieval Engine
 *
 * Description:
 *   Central header for all shared types, macros, and function declarations.
 *   Every .c translation unit includes only this file; no system headers are
 *   duplicated across modules.
 *
 * Audit fixes applied here:
 *   - FNAME_SIZE raised from 15 to 64   : original 15 overflowed on any real path.
 *   - WORD_SIZE  raised from 15 to 64   : tokens longer than 14 chars silently corrupted data.
 *   - update_link_table signature fixed  : was Wlist *head[] (array-of-ptr decay), now
 *     Wlist **head (explicit double pointer) to match every call site.
 *   - write_databasefile signature fixed : was FILE **databasefile (never dereferenced
 *     correctly), now FILE *databasefile — plain pointer, matches every call site.
 *   - hash_function() stub added with implementation in inverted_index.c.
 */

#ifndef INVERTED_INDEX_H
#define INVERTED_INDEX_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>

/* ── Return-code macros ───────────────────────────────────────────────────── */
#define SUCCESS            0
#define FAILURE           -1
#define FILE_EMPTY        -2
#define FILE_NOTAVAILABLE -3
#define REPEATATION       -4   /* kept original spelling intentionally */

/* ── Size constants ───────────────────────────────────────────────────────── */
/*
 * 64 chars covers typical filenames and words encountered in real documents.
 * The original value of 15 caused silent stack buffer overflows whenever a
 * filename like "documents/report_q3.txt" or a word like "implementation"
 * was processed.
 */
#define FNAME_SIZE 64
#define WORD_SIZE  64

/* ── Hash table width ─────────────────────────────────────────────────────── */
/*
 * Buckets 0-25 map to letters a-z.
 * Bucket  26   holds all tokens whose first character is non-alphabetic.
 */
#define HASH_SIZE 27

typedef char data_t;

/* ── Flist: singly-linked list of input filenames ─────────────────────────── */
typedef struct file_node
{
    data_t           file_name[FNAME_SIZE];
    struct file_node *link;
} Flist;

/* ── Ltable: per-file occurrence record attached to a Wlist node ──────────── */
typedef struct linkTable_node
{
    int                    word_count;            /* occurrences in this file  */
    data_t                 file_name[FNAME_SIZE];
    struct linkTable_node *table_link;            /* next file that has word   */
} Ltable;

/* ── Wlist: one node per unique word; hangs off hash table bucket ─────────── */
typedef struct word_node
{
    int             file_count;          /* number of distinct files with word */
    data_t          word[WORD_SIZE];
    Ltable         *Tlink;               /* head of this word's Ltable chain   */
    struct word_node *link;              /* next word in same hash bucket      */
} Wlist;

/* ── file_validation.c ───────────────────────────────────────────────────── */
void file_validation_n_file_list(Flist **f_head, char *argv[]);
int  isFileEmpty(char *filename);
int  to_create_list_of_files(Flist **f_head, char *name);

/* ── create_database.c ───────────────────────────────────────────────────── */
void create_database(Flist *f_head, Wlist *head[]);
void read_datafile(Flist *file, Wlist *head[], char *filename);
int  update_word_count(Wlist **head, char *file_name);

/* ── insert_last.c ────────────────────────────────────────────────────────── */
int insert_at_last(Wlist **head, data_t *data, const char *filename);

/*
 * Signature fix: was update_link_table(Wlist *head[])
 * An array parameter decays to a pointer-to-pointer but the type written as
 * Wlist*[] is misleading and produced wrong calling-convention behaviour on
 * 64-bit targets.  The correct explicit form is Wlist **.
 */
int update_link_table(Wlist **head, const char *filename);

/* ── update_database.c ───────────────────────────────────────────────────── */
int update_database(Wlist *head[], Flist **f_head);

/* ── display_database.c ──────────────────────────────────────────────────── */
void display_database(Wlist *head[]);
int  print_word_count(Wlist *head);

/* ── search.c ────────────────────────────────────────────────────────────── */
int search(Wlist *head, char *word);

/* ── save_database.c ─────────────────────────────────────────────────────── */
int  save_database(Wlist *head[]);

/*
 * Signature fix: was FILE **databasefile.
 * The implementation called fprintf(databasefile, ...) directly — treating
 * a double pointer as a FILE* — which is undefined behaviour.  Every call
 * site passed a plain FILE*, so the parameter is now FILE*.
 */
void write_databasefile(Wlist *head, FILE *databasefile);

/* ── utils (inverted_index.c) ─────────────────────────────────────────────── */
int hash_function(const char *word);

#endif /* INVERTED_INDEX_H */
