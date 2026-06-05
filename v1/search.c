#include "inverted_Search.h"

int search(Wlist *head, char *word)
{
    //check list empty or not
    if(head == NULL)
    {
        printf("list is empty , search not possible\n");
        return FAILURE;
    }

    //list is not empty 
    //traverse through the list
    while(head)
    {
        if (head->word == NULL || word == NULL)
        {
            printf("Invalid word data. Either search word or list word is NULL\n");
            return FAILURE;
        }
        //compare search word with each node words 
        if(!strcmp(head->word , word))
        {
            printf("Word '%s' is present in %d file/s\n" , word , head->file_count);
            
            //create local reference pointer
            Ltable *thead= head->Tlink;
            
            //traverse through the Ltable till last node
            while(thead)
            {
                printf("In file %s   %d time/s\n", thead->file_name , thead->word_count);
                thead = thead->table_link;
            }
            printf("\n");
            return SUCCESS;
        }
        head = head->link;
    }
    printf("Search word not found\n");
    return FAILURE;
}