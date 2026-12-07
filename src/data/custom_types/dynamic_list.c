#include <string.h>
#include <stdio.h>
#include "dynamic_list.h"

void list_init(List *list, size_t elem_size)
{
  list->data        = NULL;
  list->elem_size   = elem_size;
  list->size        = list->capacity = 0;
}

void list_push(List *list, const void *item)
{
  if (list->size == list->capacity)
  {
    list->capacity  = list->capacity == 0 ? 4 : list->capacity * 2;
    list->data      = realloc(list->data, list->capacity * list->elem_size);
  }
  void *slot = (char *)list->data + (list->size * list->elem_size); // data's address + item counts (in elem_size)
  memcpy(slot, item, list->elem_size);
  list->size++;
}

void *list_get(List *list, size_t index)
{
  if (index >= list->size) return NULL;
  return (char *)list->data + (index * list->elem_size);
}

void *list_find(List *list, const void *key, int (*compare)(const void *a, const void *b))
{
  for (int i = 0; i < list->size; i++)
  {
    void *elem = list_get(list, i);
    if(compare(key, elem) == 0) return elem;
  }
  return NULL;
}

void *list_find_sorted(List *list, const void *key,
                       int (*bisect_compare)(const void *a, const void *b), int (*eq_compare)(const void *a, const void *b))
{
  size_t idx = bisect_left(list, key, bisect_compare);
  if (idx < 0 || idx >= list->size) return NULL;

  for (size_t i = idx; i < list->size; i++)
  {
    void *elem = list_get(list, i);
    if (bisect_compare(key, elem) < 0) break;
    if (eq_compare(key, elem) == 0) return elem;
  }
  return NULL;
}

void list_sort_by(List *list, int (*compare)(const void *a, const void *b))
{
  qsort(list->data, list->size, list->elem_size, compare);
}

// This will sort the list the therefore lose the original order
void list_remove_dups(List *list, int (*compare)(const void *a, const void *b), int (*equal)(const void *a, const void *b))
{
  if (!list || list->size < 2) return;
  list_sort_by(list, compare);

  unsigned char *base = (unsigned char *)list->data;
  size_t elem_size = list->elem_size;
  size_t write_idx = 1;

  for (size_t read_idx = 1; read_idx < list->size; read_idx++)
  {
    void *curr_item = base + read_idx * elem_size;
    void *last_item = base + (write_idx - 1) * elem_size;
    if (equal(last_item, curr_item) != 0)
    {
      if (write_idx != read_idx)
        memcpy(base + write_idx * elem_size, curr_item, elem_size);
      write_idx++;
    }
  }
  list->size = write_idx;
}

int bisect_right(List *list, const void *target, int (*compare)(const void *a, const void *b))
{
  int low = 0;
  int high = (int)list->size;
  int mid;

  while (low < high)
  {
    mid = low + (high - low) / 2;
    void *mid_item = list_get(list, mid);
    if (compare(target, mid_item) < 0) high = mid;
    else low = mid + 1;
  }

  return low;
}

int bisect_left(List *list, const void *target, int (*compare)(const void *a, const void *b))
{
  int low = 0;
  int high = (int)list->size;
  int mid;

  while (low < high)
  {
    mid = low + (high - low) / 2;
    void *mid_item = list_get(list, mid);
    if (compare(target, mid_item) > 0) low = mid + 1;
    else high = mid;
  }

  return low;
}

void list_shrink(List *list)
{
  if (!list || list->size >= list->capacity) return;
  if (list->size == 0)
  {
    free(list->data);
    list->data = NULL;
    list->capacity = 0;
    return;
  }

  void *shrunk = realloc(list->data, list->size * list->elem_size);
  if (shrunk == NULL) return;

  list->data     = shrunk;
  list->capacity = list->size;
}

void list_clear(List *list)
{
  if (!list) return;
  list->size = 0;
}

void list_free(List *list)
{
  if (!list) return;
  free(list->data);
  list->data = NULL;
  list->size = list->capacity = 0;
}

bool list_update(List *list, size_t index, const void *item)
{
  if (index >= list->size) return false;
  void *slot = (char *)list->data + (index * list->elem_size);
  memcpy(slot, item, list-> elem_size);
  return true;
}

bool list_remove_last_swap(List *list, size_t index)
{
  if (index >= list->size) return false;
  void *target = (char *)list->data + (index * list->elem_size);
  void *last   = (char *)list->data + ((list->size - 1) * list->elem_size);
  if (target != last) memcpy(target, last, list->elem_size);
  list->size--;
  return true;
}

void list_print(const List *list, void (*print_elem)(const void *elem), const char *header)
{
  printf("%s [", header);
  for (size_t i = 0; i < list->size; i++)
  {
    if (i == 0) printf("\n");
    const void *elem = (const char *)list->data + (i * list->elem_size);
    printf("  ");
    print_elem(elem);
    printf("\n");
  }
  printf("]\n");
}
