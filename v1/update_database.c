#include "inverted_Search.h"

int update_database(Wlist *head[], Flist **f_head)
{
    char file_name[FNAME_SIZE];
    printf("Enter the new file name: "); // prompt the user to enter
    scanf("%s", file_name);

    // validation (copy and paste for single file validation)
    // validate the file_name
    int empty = isFileEmpty(file_name);
    if (empty == FILE_NOTAVAILABLE)
    {
        printf("File : %s is not available\n", file_name);
        printf("Hence we are not adding into the file list\n");
        return FAILURE;
    }
    else if (empty == FILE_EMPTY)
    {
        printf("File : %s is not having any contents in it\n", file_name);
        printf("Hence we are not adding into the file list\n");
        return FAILURE;
    }

    // Insert into file list
    int ret_val = to_create_list_of_files(f_head, file_name);

    if (ret_val == SUCCESS)
    {
        printf("Successful : Inserting the file name : %s into the file linked list\n", file_name);

        //Traverse the file list to find the new node
        Flist *temp = *f_head;
        while (temp)
        {
            if (!strcmp(temp->file_name, file_name))
            {
                //Create database entries for this file only
                create_database(temp, head);
                break; 
            }
            temp = temp->link;
        }

        printf("Successful : Updated database with file : %s", file_name);
        return SUCCESS;
    }
    else if (ret_val == REPEATATION)
    {
        printf("This file name : %s is repeated, Hence we are not adding to the list\n", file_name);
        return FAILURE;
    }
    else
    {
        printf("Failure while adding %s to file list\n", file_name);
        return FAILURE;
    }
}