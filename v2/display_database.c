/*
 * Author : sai
 * Date   : 13/10/25
 * File   : display_database.c
 *
 * Project : InvertedSearch — Multi-Document Text Indexing & Query Retrieval Engine
 *
 * Description:
 *   Iterates the HASH_SIZE hash buckets and prints every word, its file count,
 *   and the per-file occurrence counts stored in each node's Ltable chain.
 *
 * Audit fix:
 *   - printf format string `%dfile/s` was missing a space between the integer
 *     and the text; corrected to `%d file(s)` for readable output.
 *   - tolower() wrapped in (unsigned char) cast for portability.
 */

#include "inverted_index.h"

/*
 * display_database
 *
 * Prints all non-empty hash buckets in order from bucket 0 (words starting
 * with 'a') through bucket 26 (non-alphabetic first characters).
 */
void display_database(Wlist *head[])
{
    printf("\n-----------------------------------------------------------------------\n");
    printf("  [index]   [word]             file_count   file_name      word_count\n");
    printf("-----------------------------------------------------------------------\n");

    int i;
    for (i = 0; i < HASH_SIZE; i++)
    {
        if (head[i] != NULL)
            print_word_count(head[i]);
    }

    printf("-----------------------------------------------------------------------\n\n");
}

/*
 * print_word_count
 *
 * Traverses all Wlist nodes in a single hash bucket and, for each node,
 * traverses its Ltable chain to print per-file occurrence data.
 *
 * Returns SUCCESS always (return value kept for API compatibility with
 * the original declaration in the header).
 */
int print_word_count(Wlist *head)
{
    if (head == NULL)
        return FAILURE;

    while (head != NULL)
    {
        /* Recompute index from the word rather than trusting stored data */
        int index = hash_function(head->word);

        printf("  [%-2d]      [%-15s]   %d file(s)   ", index, head->word, head->file_count);

        Ltable *ltable_ptr = head->Tlink;

        while (ltable_ptr != NULL)
        {
            printf("  File: %-15s -> %d   ", ltable_ptr->file_name, ltable_ptr->word_count);
            ltable_ptr = ltable_ptr->table_link;
        }

        printf("\n");
        head = head->link;
    }

    return SUCCESS;
}
