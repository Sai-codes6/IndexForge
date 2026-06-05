/*
    Name : Deepika
    Date : 20/9/25
    Project Name: Inverted Search

    Project Description: The purpose of storing an index is to optimize speed and performance in finding relevant documents
    for a search query. Without an index, the search engine would scan every document in the corpus, which would require
    considerable time and computing power.

    An inverted index is an index data structure storing a mapping from content, such as words or numbers, to its
    locations in a database file, or in a document or a set of documents. The purpose of an inverted index is to allow
    fast full text searches, at the cost of increased processing when a document is added to the database. The inverted
    file may be the database file itself, rather than its index. It is the most popular data structure used in document
    retrieval systems, used on a large scale for example in search engines
*/

#include "inverted_Search.h"

int main(int argc, char *argv[])
{
    system("clear");

    // variable declaration
    char option;
    int choice;

    Wlist *head[27] = {NULL};

    // Validate CLA
    if (argc < 2)
    {
        printf("Enter the valid no. arguments\n");
        printf("./Slist.exe file1.txt file2.txt ....or\n./a.out file1.txt file2.txt....\n");
        return 0;
    }

    // declare file head pointer
    Flist *f_head = NULL;
    
    // validation
    file_validation_n_file_list(&f_head, argv);

    if (f_head == NULL)
    {
        printf("No files addes to the file Linked Lits\n");
        printf("Hence process got terminated\n");
        return FAILURE;
    }

    // prompt the user for choice
    /*
    Select your choice among following options:
    1. Create DATABASE
    2. Display Database
    3. Update DATABASE
    4. Search
    5. Save Database
    Enter your choice.
    */
    do
    {
        printf("Select your choice among following options:\n");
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
            // Create Database
            create_database(f_head, head);
            break;
        case 2:
            // Display Database
            display_database(head);
            break;
        case 3:
            // Update Database
            update_database(head, &f_head);
            break;
        case 4:
            // search logic
            char word[WORD_SIZE];
            printf("Enter the word to search for: ");
            scanf("%s", word);

            int index = tolower(word[0]) % 97;
            search(head[index], word);
            break;
        case 5:
            // Save Database
            save_database(head);
            break;        
        default:
            printf("Invalid option, try again.\n");
        }
        /* check for continue */
        printf("\nDo you want to continue (y/n): ");
        scanf("\n%c", &option);

    } while (option == 'y' || option == 'Y');

    return 0;
}