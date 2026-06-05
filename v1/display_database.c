#include "inverted_Search.h"

// Function to display the database
void display_database(Wlist *head[])
{
    printf("\n------------------------------------------------------------------\n");
    printf(" [index]    [word]       file_count      File_name     word_count\n");
    printf("\n------------------------------------------------------------------\n");

    for (int i = 0; i < 27; i++)
    {
        if (head[i] != NULL)
        {
            print_word_count(head[i]);
        }
    }
}

// Print all words and their file info for a gn linked list
int print_word_count(Wlist *head)
{
    if (head == NULL)
    {
        return FAILURE;
    }

    // traverse through the Wlist till last node
    while (head != NULL)
    {
        // traverse through the list
        int index = tolower(head->word[0]) % 97; // find index

        // other than alphabet
        if (!(index >= 0 && index <= 25))
            index = 26;

        // Print word and number of files containing it
        printf(" [%-2d]      [%-7s]     %dfile/s   ", index, head->word, head->file_count);
        Ltable *Thead = head->Tlink; // creating local reference pointer

        // traverse through Ltable list
        while (Thead)
        {
            // Print file name and word occurance in that file
            printf("   File: %-10s -> %-3d", Thead->file_name, Thead->word_count);
            Thead = Thead->table_link;
        }
        printf("\n");

        head = head->link; // Move to next word
    }
    return SUCCESS;
}
