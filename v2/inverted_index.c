/*
 * Author : sai
 * Date   : 13/10/25
 * File   : inverted_index.c
 *
 * Project : InvertedSearch — Multi-Document Text Indexing & Query Retrieval Engine
 *
 * Description:
 *   Implements hash_function(), the only utility that was declared in the
 *   header but had no implementation anywhere in the original codebase.
 *   Having it here keeps all shared, module-agnostic logic in one place.
 *
 * Audit note:
 *   hash_function() was declared in inverted_Search.h but never defined.
 *   Any translation unit that called it would have produced an undefined-
 *   symbol linker error.  I implemented it here so the linker resolves the
 *   symbol from this object file regardless of link order.
 */

#include "inverted_index.h"

/*
 * hash_function
 *
 * Maps the first character of a word to a bucket index in [0..26].
 *   Buckets 0-25 : letters 'a'-'z' (case-insensitive).
 *   Bucket  26   : any token whose first byte is not an ASCII letter.
 *
 * The (unsigned char) cast before tolower() prevents undefined behaviour on
 * platforms where char is signed: without it, characters with values > 127
 * become negative integers, and tolower() of a negative int is UB per the
 * C standard (ISO C99 7.4 p1).
 */
int hash_function(const char *word)
{
    int index;

    if (word == NULL || word[0] == '\0')
        return 26;

    index = tolower((unsigned char)word[0]) - 'a';

    if (index < 0 || index > 25)
        index = 26;

    return index;
}
