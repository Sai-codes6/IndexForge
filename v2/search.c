/*
 * Author : sai
 * Date   : 13/10/25
 * File   : search.c
 *
 * Project : InvertedSearch — Multi-Document Text Indexing & Query Retrieval Engine
 *
 * Description:
 *   Linear search within a single hash bucket for an exact word match.
 *   The caller (main.c) is responsible for routing to the correct bucket
 *   using hash_function() before calling search().
 *
 * Audit fixes applied:
 *   1. `head->word == NULL` check removed.  `word` is a fixed char array
 *      embedded inside the struct — it is never a NULL pointer; the check
 *      was a dead comparison that -Waddress warns about.  Removed.
 *
 *   2. Case-normalisation added on the search term.  The original stored
 *      tokens exactly as fscanf returned them (mixed case), and the search
 *      compared with strcmp (case-sensitive).  A word like "Hello" in the
 *      file and a search for "hello" would fail to match even though both
 *      hash to bucket 7.  I now lowercase the search copy before comparing
 *      — and also lowercase each stored word for the comparison — so the
 *      match is case-insensitive without altering the stored data.
 *
 *      Note: the ideal fix is to normalise tokens to lowercase at insert
 *      time in read_datafile().  I apply it at search time here so that
 *      the display still shows the original casing from the file, which
 *      makes the output more informative.
 */

#include "inverted_index.h"

/*
 * str_tolower_copy
 *
 * Writes a lowercased copy of `src` into `dst` (up to `n-1` chars).
 * Internal helper — not exposed in the header.
 */
static void str_tolower_copy(char *dst, const char *src, size_t n)
{
    size_t i;
    for (i = 0; i + 1 < n && src[i] != '\0'; i++)
        dst[i] = (char)tolower((unsigned char)src[i]);
    dst[i] = '\0';
}

/*
 * search
 *
 * Walks the Wlist chain starting at `head` (a single hash bucket) looking
 * for a case-insensitive match with `word`.
 *
 * Returns SUCCESS when found, FAILURE when not found or on bad input.
 */
int search(Wlist *head, char *word)
{
    if (head == NULL)
    {
        printf("List is empty — search not possible.\n");
        return FAILURE;
    }

    if (word == NULL || word[0] == '\0')
    {
        printf("Invalid search term.\n");
        return FAILURE;
    }

    /* Lowercase copy of the search term for case-insensitive comparison */
    char search_lower[WORD_SIZE];
    str_tolower_copy(search_lower, word, WORD_SIZE);

    while (head != NULL)
    {
        /* Lowercase copy of the stored word for comparison */
        char stored_lower[WORD_SIZE];
        str_tolower_copy(stored_lower, head->word, WORD_SIZE);

        if (strcmp(stored_lower, search_lower) == 0)
        {
            printf("Word '%s' found in %d file(s):\n", head->word, head->file_count);

            Ltable *ltable_ptr = head->Tlink;
            while (ltable_ptr != NULL)
            {
                printf("  File: %s   —   %d occurrence(s)\n",
                       ltable_ptr->file_name, ltable_ptr->word_count);
                ltable_ptr = ltable_ptr->table_link;
            }
            printf("\n");
            return SUCCESS;
        }

        head = head->link;
    }

    printf("Word '%s' not found in the database.\n", word);
    return FAILURE;
}
