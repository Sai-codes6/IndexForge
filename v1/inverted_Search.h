#ifndef INVERTED_SEARCH_H
#define INVERTED_SEARCH_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <ctype.h>
#include <errno.h>

//defining macros
#define FAILURE   -1
#define SUCCESS    0
#define FNAME_SIZE 15
#define WORD_SIZE 15
#define FILE_EMPTY -2
#define FILE_NOTAVAILABLE -3
#define REPEATATION -4

typedef char data_t;

/* Structure for file list 
 * stores a file name and link to the next file
 */
 typedef struct file_node
{
	data_t file_name[FNAME_SIZE];
	struct file_node *link;  // Pointer to next file node

}Flist;

/* Structure for link table 
 * link to next file occurrence of the same word
 */
typedef struct linkTable_node
{
	int word_count; // to count word occurance
	data_t file_name[FNAME_SIZE];
	struct linkTable_node *table_link;  // pointer to next file link
}Ltable;

/* structure to store word count 
 * stores a word, how many files contain it,and link to its link table (file details)
 */
 typedef struct word_node
{
	// Number of files containing this word
	int file_count;
	data_t word[WORD_SIZE];
	Ltable *Tlink;  // pointer to link table
	struct word_node *link; //points to next word in the list

}Wlist;

//Function to Validate input files and create file linked list
void file_validation_n_file_list(Flist **f_head, char *argv[]);

//to check if file is empty
int isFileEmpty(char *filename);

//create a new file node and add to file list
int to_create_list_of_files(Flist **f_head, char *name);

//create database words and file info for all input files
void create_database(Flist *f_head, Wlist *head[]);

// read contents of a file and insert words into database
void read_datafile(Flist *file, Wlist *head[], char *filename);

// create word_list
int insert_at_last(Wlist **head, data_t *data);

// update linktable
int update_link_table(Wlist *head[]);

// update word count
int update_word_count(Wlist ** head, char * file_name);

// print_word_count
int print_word_count(Wlist *head);

//searching a word
int search( Wlist *head, char *word);

//display database
void display_database( Wlist *head[]);

//save_databse
int save_database( Wlist *head[]);

//write in to file
void write_databasefile(Wlist *head, FILE** databasefile);

//update 
int update_database( Wlist *head[], Flist **f_head);

// function to map work and index
int hash_function(const char *word);

// check if file exists
int isfileexist(char *filename);

#endif
