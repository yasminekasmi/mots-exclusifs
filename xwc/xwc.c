#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <ctype.h>
#include <string.h>
#include "hashtable.h"
#include "holdall.h"

#define SIZE_INIT 5
#define CAPACITY_MULT 2

//struct file_occur file_occur: type de structure qui regroupe les
//informations nécessaires de la valeur associée à une clé (le mot lu ) dans la
//table de hashage.
typedef struct file_occur file_occur;

//  str_hashfun : l'une des fonctions de pré-hachage conseillées par Kernighan
//  et Pike pour les chaines de caractères.
size_t str_hashfun(const char *s);

//strcopy :tente de copier la chaine de caractère pointée par src vers une zone
//mémoire allouée, renvoie NULL si src vaut NULL, un pointeur vers la chaine
//recopiée sinon.
char *strcopy(char *src);

//  rfree : libère la zone mémoire pointée par ptr et renvoie zéro.
int rfree(void *ptr);

// scptr_display : affiche sur la sortie standard le mot,le caractère de
// tabulation, et le nombre d'occurrence.Renvoie zéro en cas de succès.
int scptr_display(file_occur *t);

//remove_spaces :ignore les espaces qui suivent un espace lu et remet le premier caractère non espace lu dans le fichier.
int remove_spaces(FILE *stream);

struct file_occur {
  char *keyref;
  size_t nb_occur;
  int num_file;
  bool etat;
};

int main(int argc, char *argv[]) {
  int r = EXIT_SUCCESS;
  hashtable *ht = hashtable_empty((int (*)(const void *, const void *))strcmp,
      (size_t (*)(const void *))str_hashfun);
  holdall *ha = holdall_empty();
  if (ht == NULL || ha == NULL) {
    goto error_capacity;
  }
  for (int i = 1; i < argc; i++) {
    if (strncmp(argv[i], "-", 1) == 0 && strlen(argv[i]) <= 3) {
      fprintf(stderr, "options non traitée ");
      goto error;
    }
    FILE *file = fopen(argv[i], "r");
    if (file == NULL) {
      fprintf(stderr, "Error opening file: %s\n", argv[i]);
      continue;
    }
    char *mot = malloc(SIZE_INIT + 1);
    if (mot == NULL) {
      goto error_capacity;
    }
    size_t length = SIZE_INIT + 1;
    size_t j = 0;
    int c;
    while ((c = fgetc(file)) != EOF) {
      if (!isspace(c)) {
        if (j == length - 1) {
          length *= CAPACITY_MULT;
          char *tmp = realloc(mot, length);
          if (tmp == NULL) {
            free(mot);
            goto error_capacity;
          }
          mot = tmp;
        }
        mot[j] = (char) c;
        j++;
      } else if (remove_spaces(file) != 0) {
        fprintf(stderr, "Error processing file: %s\n", argv[i]);
        goto error;
      } else {
        mot[j] = '\0';
        j = 0;
        file_occur *ref = hashtable_search(ht, mot);
        if (ref == NULL) {
          file_occur *q = malloc(sizeof *q);
          if (q == NULL) {
            free(mot);
            goto error_capacity;
          }
          q->keyref = strcopy(mot);
          q->nb_occur = 1;
          q->num_file = i;
          q->etat = true;
          void *p = hashtable_add(ht, q->keyref, q);
          if (p == NULL) {
            free(mot);
            free(q);
            goto error_capacity;
          }
          int h = holdall_put(ha, q);
          if (h != 0) {
            free(mot);
            free(q);
            goto error_capacity;
          }
        } else if (ref->num_file != i) {
          ref->etat = false;
        } else {
          ref->nb_occur += 1;
        }
      }
      if (ferror(file)) {
        fprintf(stderr, "Error processing file: %s\n", argv[i]);
        goto error;
      }
    }
    free(mot);
    if (fclose(file) != 0) {
      goto error_close;
    }
  }
  for (int i = 1; i < argc; i++) {
    printf("\t%s", argv[i]);
  }
  printf("\n");
  holdall_apply(ha, (int (*)(void *))scptr_display);
  goto dispose;
  goto dispose;
error_capacity:
  fprintf(stderr, "*** Error: Not enough memory\n");
  goto error;
error_close:
  fprintf(stderr, "*** Error: A closing error occurs\n");
  goto error;
error:
  r = EXIT_FAILURE;
  goto dispose;
dispose:
  hashtable_dispose(&ht);
  if (ha != NULL) {
    holdall_apply(ha, rfree);
  }
  holdall_dispose(&ha);
  return r;
}

size_t str_hashfun(const char *s) {
  size_t h = 0;
  for (const unsigned char *p = (const unsigned char *) s; *p != '\0'; ++p) {
    h = 37 * h + *p;
  }
  return h;
}

char *strcopy(char *src) {
  char *dest = malloc(strlen(src) + 1);
  if (dest == NULL) {
    return NULL;
  }
  strcpy(dest, src);
  return dest;
}

int rfree(void *ptr) {
  free(ptr);
  return 0;
}

int scptr_display(file_occur *t) {
  if (t->etat) {
    printf("%s", t->keyref);
    for (int i = 0; i < t->num_file; ++i) {
      printf("\t");
    }
    printf("%zu", t->nb_occur);
    printf("\n");
  }
  free(t->keyref);
  return 0;
}

int remove_spaces(FILE *stream) {
  int c;
  c = fgetc(stream);
  if (c == EOF) {
    if (!feof(stream)) {
      return -1;
    }
    return 0;
  }
  while (isspace(c)) {
    c = fgetc(stream);
    if (c == EOF) {
      if (!feof(stream)) {
        return -1;
      }
      return 0;
    }
  }
  if (ungetc(c, stream) == EOF) {
    return -1;
  }
  return 0;
}
