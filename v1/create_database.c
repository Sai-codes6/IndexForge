#include "inverted_Search.h"

char *fname;

void create_database(Flist *f_head, Wlist *head[])
{
    // traverse through file linked list
    while (f_head)
    {
        read_datafile(f_head, head, f_head->file_name); // read the content of the file
        f_head = f_head->link;
    }
    printf("Successfully Created database");
}

// read contents of the file and creates the database
void read_datafile(Flist *file, Wlist *head[], char *filename)
{
    // open file in read mode
    FILE *fptr = fopen(filename, "r");
    int flag;
    fname = filename;

    // declare an array to store word
    char word[WORD_SIZE];

    // reading words from the file
    while (fscanf(fptr, "%s", word) != EOF)
    {
        // find index
        int index = tolower(word[0]) % 97;

        // other than alphabet
        if (!(index >= 0 && index <= 25))
        {
            index = 26;
        }
        
        flag = 1;

        // check whether words are repeated or not
        if (head[index] != NULL)
        {
            Wlist *temp = head[index];
            // compare each node word with new word
            while (temp)
            {
                // if duplicate word found
                if (!strcmp(temp->word, word))
                {
                    update_word_count(&temp, filename); // update word count in file/link table
                    flag = 0;
                    break;
                }
                temp = temp->link;
            }
            if (flag == 1)
            {
                // if words are not repeated
                insert_at_last(&head[index], word); // insert new node
            }
        }
        // if word list is empty
        else if (head[index] == NULL)
        {
            insert_at_last(&head[index], word);
        }
    }
}

// Function to update the word count
int update_word_count(Wlist **head, char *file_name)
{
    //.........3.TODO.............
    // check filenames are same or not
    // if filenames are same => increment word_count
    // if filenames are different => increment file count , create new Ltable node
    // creating local reference pointer

    if (head == NULL || *head == NULL)
    {
        return FAILURE;
    }

    Wlist *temp = *head;
    Ltable *temp1 = temp->Tlink;

    /* if names are equal, strcmp() returns 0
     * takeing !strcmp() so that condition is
     * true inside if condition
     */

    // traversing till the end of list
    while (temp1 != NULL)
    {
        if (strcmp(temp1->file_name, file_name) == 0)
        {
            // incrementing the word count
            temp1->word_count++;
            return SUCCESS;
        }
        // reached end of link table
        if (temp1->table_link == NULL)
        {
            break; 
        }
        temp1 = temp1->table_link;
    }

    // create node if the word exists, but not in this file
    Ltable *new = (Ltable *)malloc(sizeof(Ltable));
    // error check
    if (new == NULL)
    {
        return FAILURE;
    }

    // updating the node
    strcpy(new->file_name, file_name);
    new->word_count = 1;
    new->table_link = NULL;

    // updating last node link with the address of new node
    temp1->table_link = new;

    // incrementing the file count
    temp->file_count++;

    return SUCCESS;
}