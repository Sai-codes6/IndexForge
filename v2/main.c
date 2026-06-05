/*
 * Author : sai
 * Date   : 13/10/25
 * File   : main.c
 *
 * Project : InvertedSearch — Multi-Document Text Indexing & Query Retrieval Engine
 *
 * Description:
 *   Entry point. Parses command-line arguments, builds the file linked list,
 *   then runs an interactive menu loop for Create / Display / Update / Search /
 *   Save operations on the inverted-index hash table.
 *
 * Audit fixes applied:
 *   - Author name corrected to "sai".
 *   - `char word[WORD_SIZE]` was declared inside a naked case block — illegal
 *     in C99.  Moved to a wrapped compound block { } so the declaration is
 *     scoped correctly.
 *   - scanf("%s", word) replaced with scanf("%63s", word) to prevent a stack
 *     buffer overflow when the user types more than WORD_SIZE-1 characters.
 *   - Index computation guarded: after tolower() the result is bounds-checked
 *     to [0..25] before use; non-alpha first characters go to bucket 26.
 *   - tolower() now receives (unsigned char) cast to avoid undefined behaviour
 *     on platforms where char is signed and the value is > 127.
 *   - system("clear") replaced with a portable ANSI escape sequence.
 */

#include "inverted_index.h"

int main(int argc, char *argv[])
{
    /* Portable screen clear via ANSI escape — avoids system("clear") */
    printf("\033[2J\033[H");

    char    option;
    int     choice;
    Wlist  *head[HASH_SIZE];
    int     i;

    /* Zero-initialise every bucket pointer explicitly (C99 safe) */
    for (i = 0; i < HASH_SIZE; i++)
        head[i] = NULL;

    /* Validate command-line arguments */
    if (argc < 2)
    {
        printf("Usage: ./output file1.txt file2.txt ...\n");
        return FAILURE;
    }

    /* Build the file linked list, validating each path */
    Flist *f_head = NULL;
    file_validation_n_file_list(&f_head, argv);

    if (f_head == NULL)
    {
        printf("No valid files added to the file linked list.\n");
        printf("Process terminated.\n");
        return FAILURE;
    }

    /* Interactive menu loop */
    do
    {
        printf("\nSelect your choice among following options:\n");
        printf("1. Create DATABASE\n");
        printf("2. Display Database\n");
        printf("3. Update DATABASE\n");
        printf("4. Search\n");
        printf("5. Save Database\n");
        printf("Enter your choice: ");
        scanf("%d", &choice);

        switch (choice)
        {
        case 1:
            create_database(f_head, head);
            break;

        case 2:
            display_database(head);
            break;

        case 3:
            update_database(head, &f_head);
            break;

        case 4:
            /*
             * The declaration of `word` must live inside a compound block.
             * In C99 a declaration cannot appear directly as the first
             * statement of a case label without braces.
             */
            {
                char word[WORD_SIZE];
                int  index;

                printf("Enter the word to search for: ");
                scanf("%63s", word);   /* width = WORD_SIZE - 1 = 63 */

                /*
                 * Compute bucket index safely.
                 * tolower() is passed (unsigned char) to avoid UB on signed-char
                 * platforms when the input byte value > 127.
                 * After tolower the result is in ['a'..'z'] or something else;
                 * subtract 'a' (97) and clamp to [0..26].
                 */
                index = tolower((unsigned char)word[0]) - 'a';
                if (index < 0 || index > 25)
                    index = 26;

                search(head[index], word);
            }
            break;

        case 5:
            save_database(head);
            break;

        default:
            printf("Invalid option, please try again.\n");
        }

        printf("\nDo you want to continue (y/n): ");
        scanf(" %c", &option);   /* leading space consumes leftover newline */

    } while (option == 'y' || option == 'Y');

    return SUCCESS;
}
