/*
 * Author : sai
 * Date   : 13/10/25
 * File   : create_database.c
 *
 * Project : InvertedSearch — Multi-Document Text Indexing & Query Retrieval Engine
 *
 * Description:
 *   Walks the Flist to open each input file and tokenise its contents into
 *   the inverted-index hash table (Wlist *head[HASH_SIZE]).  For each token
 *   it either inserts a new Wlist node or increments an existing Ltable entry.
 *
 * Audit fixes applied:
 *   1. Global `char *fname` removed.  The filename is now passed explicitly
 *      to read_datafile() and then forwarded to insert_at_last().  This
 *      eliminates the shared-mutable-global hazard identified in the audit.
 *
 *   2. fopen() return value checked.  The original fell straight into an
 *      fscanf loop after fopen without any NULL check; if the file was
 *      deleted or its permissions changed between validation and this call,
 *      the fscanf would dereference a NULL FILE* and crash.
 *
 *   3. fscanf width limit added: `fscanf(fptr, "%63s", word)` — WORD_SIZE
 *      is 64, so 63 characters + null terminator.  The original `%s` with
 *      no width limit caused a stack buffer overflow on any token >= 15
 *      characters (old WORD_SIZE).
 *
 *   4. fclose(fptr) added after the read loop.  The original leaked the file
 *      handle every time read_datafile was called.
 *
 *   5. tolower() cast to (unsigned char) throughout to prevent UB on signed-
 *      char platforms where character values > 127 are negative integers.
 *
 *   6. insert_at_last() call updated to pass filename explicitly (audit fix
 *      matching insert_last.c signature change).
 *
 *   7. update_word_count called with &temp where temp is the matching node
 *      pointer.  This is valid: update_word_count only traverses the Ltable
 *      chain from *head, it does not re-link the Wlist chain, so receiving a
 *      pointer to a local node pointer is safe and semantically correct.
 */

#include "inverted_index.h"

/*
 * create_database
 *
 * Iterates the entire Flist and processes each file into the hash table.
 */
void create_database(Flist *f_head, Wlist *head[])
{
    Flist *current = f_head;

    while (current != NULL)
    {
        read_datafile(current, head, current->file_name);
        current = current->link;
    }

    printf("Database created successfully.\n");
}

/*
 * read_datafile
 *
 * Opens `filename`, reads every whitespace-delimited token, and inserts
 * or updates the token in the hash table bucket determined by its first char.
 */
void read_datafile(Flist *file, Wlist *head[], char *filename)
{
    (void)file;   /* `file` parameter kept for API compatibility; filename used directly */

    FILE *fptr = fopen(filename, "r");
    if (fptr == NULL)
    {
        printf("Error: could not open file '%s' for reading: %s\n",
               filename, strerror(errno));
        return;
    }

    char word[WORD_SIZE];

    /*
     * Width specifier = WORD_SIZE - 1 = 63.
     * Prevents stack overflow when a token in the file is longer than the
     * buffer — the original `%s` had no such guard.
     */
    while (fscanf(fptr, "%63s", word) != EOF)
    {
        /* Compute bucket index using the safe helper */
        int index = hash_function(word);

        int flag = 1;   /* 1 = word not yet found in this bucket */

        if (head[index] != NULL)
        {
            Wlist *temp = head[index];

            while (temp != NULL)
            {
                if (strcmp(temp->word, word) == 0)
                {
                    /*
                     * Word already in table — update the Ltable chain for
                     * this file.  Passing &temp is intentional: the function
                     * only traverses temp->Tlink; it does not modify temp
                     * itself or any node pointer in the Wlist chain.
                     */
                    update_word_count(&temp, filename);
                    flag = 0;
                    break;
                }
                temp = temp->link;
            }
        }

        if (flag == 1)
        {
            /* New word: append node to bucket and attach first Ltable entry */
            if (insert_at_last(&head[index], word, filename) == FAILURE)
            {
                printf("Error: failed to allocate memory for word '%s'.\n", word);
            }
        }
    }

    fclose(fptr);   /* Fixed: original never closed this handle */
}

/*
 * update_word_count
 *
 * Given a pointer to the Wlist node whose word matched (*head), traverse
 * its Ltable chain to find the entry for file_name and increment word_count.
 * If no Ltable entry exists for file_name yet, allocate a new one and
 * append it, incrementing the node's file_count.
 *
 * Returns SUCCESS or FAILURE.
 */
int update_word_count(Wlist **head, char *file_name)
{
    if (head == NULL || *head == NULL)
        return FAILURE;

    Wlist  *wnode = *head;
    Ltable *temp  = wnode->Tlink;
    Ltable *prev  = NULL;

    /* Walk Ltable chain looking for an existing entry for this file */
    while (temp != NULL)
    {
        if (strcmp(temp->file_name, file_name) == 0)
        {
            temp->word_count++;
            return SUCCESS;
        }
        prev = temp;
        temp = temp->table_link;
    }

    /*
     * No Ltable entry for this file yet.
     * `prev` now points to the last node (guaranteed non-NULL because
     *  insert_at_last always creates at least one Ltable node via
     *  update_link_table before placing the Wlist node in the table).
     */
    Ltable *new_node = (Ltable *)malloc(sizeof(Ltable));
    if (new_node == NULL)
        return FAILURE;

    strncpy(new_node->file_name, file_name, FNAME_SIZE - 1);
    new_node->file_name[FNAME_SIZE - 1] = '\0';
    new_node->word_count  = 1;
    new_node->table_link  = NULL;

    prev->table_link = new_node;

    /* One more distinct file contains this word */
    wnode->file_count++;

    return SUCCESS;
}
