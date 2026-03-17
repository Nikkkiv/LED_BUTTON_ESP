#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint8_t data[256];
    size_t head;
    size_t tail;
    size_t count;
} ringbuf256_t;

void ringbuf256_init(ringbuf256_t *rb);
void ringbuf256_reset(ringbuf256_t *rb);

bool ringbuf256_push(ringbuf256_t *rb, uint8_t byte);
bool ringbuf256_pop(ringbuf256_t *rb, uint8_t *byte);

size_t ringbuf256_count(const ringbuf256_t *rb);
bool ringbuf256_is_empty(const ringbuf256_t *rb);
bool ringbuf256_is_full(const ringbuf256_t *rb);

/* Возвращает true, если найдена законченная строка до '\n'.
 * Из буфера строка удаляется.
 * CR/LF в out не попадают.
 */
bool ringbuf256_read_line(ringbuf256_t *rb, char *out, size_t out_size);