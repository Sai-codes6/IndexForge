/*
 * Author : sai
 * Date   : 13/10/25
 * File   : insert_last.c
 *
 * Project : InvertedSearch — Multi-Document Text Indexing & Query Retrieval Engine
 *
 * Description:
 *   Provides insert_at_last() to append a new Wlist node to a hash bucket,
 *   and update_link_table() to attach the initial Ltable record to that node.
 *
 * Audit fixes applied:
 *   1. Global `char *fname` removed entirely.  The original design threaded
 *      the current filename through a file-scope global pointer that was set
 *      in create_database.c and read in insert_last.c — a classic shared-
 *      mutable-state hazard.  If two files were ever processed concurrently,
 *      or if a call sequence changed order, the wrong filename would be stored
 *      in the Ltable node.  Both functions now receive the filename as an
 *      explicit const char * parameter.
 *
 *   2. update_link_table signature corrected from `Wlist *head[]` to
 *      `Wlist **head`.  An array parameter written as T*[] decays to T**,
 *      so they are equivalent at the ABI level, but the mismatch between the
 *      declaration style, the call site (&new where new is Wlist*), and the
 *      body's (*head)->Tlink dereference caused warnings and potential
 *      miscompilation on strict compilers.  Explicitly using Wlist** makes
 *      the intent unambiguous.
 *
 *   3. strncpy used instead of strcpy for all filename and word copies to
 *      prevent overflow if the caller somehow passes a string longer than
 *      the buffer (defense in depth).
 */

#include "inverted_index.h"

/*
 * insert_at_last
 *
 * Allocates a new Wlist node, copies `data` into its word field, calls
 * update_link_table() to attach the first Ltable entry for `filename`,
 * then appends the node to the bucket list at *head.
 *
 * Parameters:
 *   head     - pointer to the bucket's head pointer
 *   data     - the word string to store
 *   filename - the file in which this word was first encountered
 *
 * Returns SUCCESS or FAILURE.
 */
int insert_at_last(Wlist **head, data_t *data, const char *filename)
{
    /* Allocate new Wlist node */
    Wlist *new_node = (Wlist *)malloc(sizeof(Wlist));
    if (new_node == NULL)
        return FAILURE;

    new_node->file_count = 1;
    strncpy(new_node->word, data, WORD_SIZE - 1);
    new_node->word[WORD_SIZE - 1] = '\0';
    new_node->Tlink = NULL;
    new_node->link  = NULL;

    /* Attach the initial Ltable node for this filename */
    if (update_link_table(&new_node, filename) == FAILURE)
    {
        free(new_node);
        return FAILURE;
    }

    /* Bucket is empty — insert as head */
    if (*head == NULL)
    {
        *head = new_node;
        return SUCCESS;
    }

    /* Traverse to the last node and link */
    Wlist *temp = *head;
    while (temp->link != NULL)
        temp = temp->link;

    temp->link = new_node;
    return SUCCESS;
}

/*
 * update_link_table
 *
 * Allocates a new Ltable node for `filename` with word_count = 1 and
 * attaches it as the Tlink of the Wlist node pointed to by *head.
 *
 * Parameters:
 *   head     - Wlist** pointing to the newly created Wlist node
 *   filename - name of the file where the word was found
 *
 * Returns SUCCESS or FAILURE.
 *
 * Signature fix: was `Wlist *head[]` which, while ABI-equivalent to Wlist**
 * on most platforms, is semantically misleading and triggered -Warray-parameter
 * warnings under -Wextra.  Using Wlist** is explicit and warning-free.
 */
int update_link_table(Wlist **head, const char *filename)
{
    Ltable *new_node = (Ltable *)malloc(sizeof(Ltable));
    if (new_node == NULL)
        return FAILURE;

    new_node->word_count = 1;
    strncpy(new_node->file_name, filename, FNAME_SIZE - 1);
    new_node->file_name[FNAME_SIZE - 1] = '\0';
    new_node->table_link = NULL;

    /* Attach to the Wlist node's Tlink field */
    (*head)->Tlink = new_node;
    return SUCCESS;
}
