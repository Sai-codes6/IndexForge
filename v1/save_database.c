#include "inverted_Search.h"

int save_database(Wlist *head[])
{
    char file_name[FNAME_SIZE];

    // prompt the user to enter new file_name for saving the database
    printf("Enter the filename to save database: ");
    scanf("%s", file_name);

    // open the file in write
    FILE *fptr = fopen(file_name, "w");

    for (int i = 0; i < 27; i++)
    {
        if (head[i] != NULL)
        {
            write_databasefile(head[i], fptr);
        }
    }
    fclose(fptr);
    
    printf("Database saved successfully to %s\n", file_name);    
    return SUCCESS;
}

void write_databasefile(Wlist *head, FILE **databasefile)
{
    //.........4.TODO............
    // #[index]  :  [word_name] : [file_count] : [file_name] : [word_count]
    
    // traverse through the Wlist till last node
    while (head != NULL)
    {
        // Write index, word, and file_count

        //find the index
        int index = tolower(head->word[0]) % 97;

        //other than alphabet 
        if (!(index >= 0 && index <= 25))
            index = 26;

        fprintf(databasefile, "[%d]\nWord is [%s]  :  file count is %d file(s)  :", index, head->word, head->file_count);

        // creating local reference pointer
        Ltable *Thead = head->Tlink;

        // traverse through the Ltable till last node
        while (Thead != NULL)
        {
            fprintf(databasefile, "  file is [%s] --- word count is %d", Thead->file_name, Thead->word_count);
            Thead = Thead->table_link;
        }
        fprintf(databasefile, "\n");
        head = head->link;
    }
}