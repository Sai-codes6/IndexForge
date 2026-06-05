/*
 * Author : sai
 * Date   : 13/10/25
 * File   : update_database.c
 *
 * Project : InvertedSearch — Multi-Document Text Indexing & Query Retrieval Engine
 *
 * Description:
 *   Handles adding a new file to an already-populated inverted index.
 *   Validates the new filename, inserts it into the Flist, and then
 *   indexes its content into the existing hash table.
 *
 * Audit fixes applied:
 *   1. scanf("%s", file_name) width-limited to scanf("%63s", file_name)
 *      to guard the FNAME_SIZE-64 stack buffer.
 *
 *   2. Redundant list re-traversal removed.  The original called
 *      to_create_list_of_files(), which appends the node at the tail,
 *      and then traversed the entire list a second time looking for the
 *      same node in order to pass it to create_database().  Instead, after
 *      a successful insertion, I call read_datafile() directly with the
 *      known filename string — no second traversal needed, and the result
 *      is identical.
 *
 *   3. create_database() call replaced with read_datafile() for a single
 *      file.  create_database() loops over the entire Flist and appends
 *      "Database created successfully" at the end, which is incorrect
 *      language for an incremental update.  read_datafile() processes
 *      only the one new file, which is the correct behaviour here.
 *
 *   4. Success message now prints the filename so the output is unambiguous.
 */

#include "inverted_index.h"

/*
 * update_database
 *
 * Prompts for a new filename, validates it, inserts it into *f_head, and
 * indexes its words into the hash table head[].
 *
 * Returns SUCCESS or FAILURE.
 */
int update_database(Wlist *head[], Flist **f_head)
{
    char file_name[FNAME_SIZE];

    printf("Enter the new file name to add: ");
    scanf("%63s", file_name);   /* width guard: FNAME_SIZE - 1 = 63 */

    /* Validate: existence and non-empty */
    int empty = isFileEmpty(file_name);

    if (empty == FILE_NOTAVAILABLE)
    {
        printf("File '%s' is not available.\n", file_name);
        printf("Not adding to the file list.\n");
        return FAILURE;
    }
    else if (empty == FILE_EMPTY)
    {
        printf("File '%s' has no content.\n", file_name);
        printf("Not adding to the file list.\n");
        return FAILURE;
    }

    /* Attempt insertion into the Flist */
    int ret_val = to_create_list_of_files(f_head, file_name);

    if (ret_val == REPEATATION)
    {
        printf("File '%s' already exists in the list — skipping.\n", file_name);
        return FAILURE;
    }
    else if (ret_val == FAILURE)
    {
        printf("Memory allocation failed while adding '%s'.\n", file_name);
        return FAILURE;
    }

    /*
     * Successful insertion.  Index only this file's words — avoid re-scanning
     * all previously registered files by calling read_datafile() directly
     * instead of create_database() (which loops the entire Flist).
     * The Flist node for this file is the one to_create_list_of_files just
     * appended; we pass a dummy Flist* here because read_datafile only uses
     * the filename string, not the node pointer itself.
     */
    printf("Successfully inserted '%s' into the file linked list.\n", file_name);

    read_datafile(NULL, head, file_name);

    printf("Database updated with file: '%s'\n", file_name);
    return SUCCESS;
}
