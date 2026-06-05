/*
 * Author : sai
 * Date   : 13/10/25
 * File   : file_validation.c
 *
 * Project : InvertedSearch — Multi-Document Text Indexing & Query Retrieval Engine
 *
 * Description:
 *   Validates each file path supplied on the command line: checks that the
 *   file exists, is readable, and is non-empty before adding it to the Flist.
 *   Also provides to_create_list_of_files() which appends a new node while
 *   detecting and rejecting duplicates.
 *
 * Audit fixes applied:
 *   1. isFileEmpty — FILE handle leak on FILE_EMPTY path: fclose() was never
 *      called before the early return.  Fixed: fclose(fptr) added before
 *      every return that follows a successful fopen().
 *   2. isFileEmpty — fall-through NULL-deref: if fopen() returns NULL for
 *      any reason other than ENOENT (e.g. EACCES — permission denied), the
 *      original code fell through without returning, then called fseek on a
 *      NULL FILE pointer causing undefined behaviour / segfault.  Fixed: an
 *      explicit else-return FAILURE covers all other fopen() failure modes.
 *   3. file_validation_n_file_list — missing printf argument: the REPEATATION
 *      branch had `printf("This file name: %s is repeated\n...")` with a %s
 *      format specifier but no corresponding argument.  This is undefined
 *      behaviour.  Fixed: argv[i] is now passed as the argument.
 *   4. to_create_list_of_files — redundant pre-loop duplicate check removed:
 *      the single-element guard `if (temp->link == NULL)` before the main
 *      while loop checked for duplicates only when the list had exactly one
 *      node, but the while loop immediately following handled the same case
 *      correctly for all list lengths.  The pre-loop block was dead code and
 *      added confusion; removed.
 */

#include "inverted_index.h"

/*
 * file_validation_n_file_list
 *
 * Iterates argv[1..] and attempts to insert each filename into the Flist.
 * Files that are missing, empty, or duplicated are reported and skipped.
 */
void file_validation_n_file_list(Flist **f_head, char *argv[])
{
    int i     = 1;
    int empty;

    while (argv[i] != NULL)
    {
        empty = isFileEmpty(argv[i]);

        if (empty == FILE_NOTAVAILABLE)
        {
            printf("File: %s is not available.\n", argv[i]);
            printf("Hence not adding it to the file linked list.\n");
            i++;
            continue;
        }
        else if (empty == FILE_EMPTY)
        {
            printf("File: %s has no content.\n", argv[i]);
            printf("Hence not adding it to the file linked list.\n");
            i++;
            continue;
        }

        /* File is valid — attempt list insertion */
        int ret_val = to_create_list_of_files(f_head, argv[i]);

        if (ret_val == SUCCESS)
        {
            printf("Successfully inserted %s into the file linked list.\n", argv[i]);
        }
        else if (ret_val == REPEATATION)
        {
            /*
             * Original had printf("This file name: %s is repeated\n ...")
             * with the %s format but no second argument — UB.
             * Fixed: argv[i] supplied as the argument.
             */
            printf("File name %s is repeated; not adding it again.\n", argv[i]);
        }
        else
        {
            printf("Failure while processing %s.\n", argv[i]);
        }

        i++;
    }
}

/*
 * isFileEmpty
 *
 * Returns:
 *   FILE_NOTAVAILABLE  if the file does not exist (errno == ENOENT) or
 *                      cannot be opened for any reason.
 *   FILE_EMPTY         if the file exists but contains zero bytes.
 *   SUCCESS            if the file exists and has content.
 *
 * Bug fixed: every fopen() success path now has a matching fclose().
 * Bug fixed: non-ENOENT fopen() failures now return FILE_NOTAVAILABLE
 *            instead of falling through to an fseek(NULL, ...) crash.
 */
int isFileEmpty(char *filename)
{
    FILE *fptr = fopen(filename, "r");

    if (fptr == NULL)
    {
        /*
         * Original code only checked errno == ENOENT and then fell through
         * on other errors, reaching fseek(NULL,...) — a guaranteed crash.
         * Any fopen failure is treated as FILE_NOTAVAILABLE here.
         */
        return FILE_NOTAVAILABLE;
    }

    /* File opened; check its size */
    fseek(fptr, 0, SEEK_END);
    long size = ftell(fptr);
    fclose(fptr);   /* always close — original leaked the handle on empty path */

    if (size == 0)
        return FILE_EMPTY;

    return SUCCESS;
}

/*
 * to_create_list_of_files
 *
 * Creates a new Flist node for `name` and appends it to the list at *f_head.
 * Returns REPEATATION if the filename already appears in the list.
 * Returns FAILURE on malloc failure.
 * Returns SUCCESS on successful insertion.
 *
 * Audit fix: the pre-loop single-node duplicate check was removed because
 * the traversal while-loop already covers that case — the redundant check
 * was dead code that obscured the logic.
 */
int to_create_list_of_files(Flist **f_head, char *name)
{
    /* Allocate new node */
    Flist *new_node = (Flist *)malloc(sizeof(Flist));
    if (new_node == NULL)
        return FAILURE;

    strncpy(new_node->file_name, name, FNAME_SIZE - 1);
    new_node->file_name[FNAME_SIZE - 1] = '\0';   /* guarantee null termination */
    new_node->link = NULL;

    /* Empty list: insert as head */
    if (*f_head == NULL)
    {
        *f_head = new_node;
        return SUCCESS;
    }

    /* Non-empty list: walk to end, checking for duplicates on the way */
    Flist *temp      = *f_head;
    Flist *temp_prev = NULL;

    while (temp != NULL)
    {
        if (strcmp(temp->file_name, name) == 0)
        {
            free(new_node);      /* avoid leaking the pre-allocated node */
            return REPEATATION;
        }
        temp_prev = temp;
        temp      = temp->link;
    }

    /* Append */
    temp_prev->link = new_node;
    return SUCCESS;
}
