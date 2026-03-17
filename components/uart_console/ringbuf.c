#include "ringbuf.h"

void ringbuf256_init(ringbuf256_t *rb)
{
    rb->head = 0;
    rb->tail = 0;
    rb->count = 0;
}

void ringbuf256_reset(ringbuf256_t *rb)
{
    ringbuf256_init(rb);
}

bool ringbuf256_push(ringbuf256_t *rb, uint8_t byte)
{
    if (rb->count >= sizeof(rb->data)) {
        return false;
    }

    rb->data[rb->head] = byte;
    rb->head = (rb->head + 1U) % sizeof(rb->data);
    rb->count++;

    return true;
}

bool ringbuf256_pop(ringbuf256_t *rb, uint8_t *byte)
{
    if (rb->count == 0U) {
        return false;
    }

    *byte = rb->data[rb->tail];
    rb->tail = (rb->tail + 1U) % sizeof(rb->data);
    rb->count--;

    return true;
}

size_t ringbuf256_count(const ringbuf256_t *rb)
{
    return rb->count;
}

bool ringbuf256_is_empty(const ringbuf256_t *rb)
{
    return rb->count == 0U;
}

bool ringbuf256_is_full(const ringbuf256_t *rb)
{
    return rb->count == sizeof(rb->data);
}

bool ringbuf256_read_line(ringbuf256_t *rb, char *out, size_t out_size)
{
    if (out == NULL || out_size == 0U) {
        return false;
    }

    bool found_eol = false;
    size_t idx = rb->tail;

    for (size_t i = 0; i < rb->count; i++) {
        uint8_t ch = rb->data[idx];
        if (ch == '\r' || ch == '\n') {
            found_eol = true;
            break;
        }
        idx = (idx + 1U) % sizeof(rb->data);
    }

    if (!found_eol) {
        return false;
    }

    size_t out_pos = 0;
    uint8_t ch;

    while (ringbuf256_pop(rb, &ch)) {
        if (ch == '\r' || ch == '\n') {
            if (!ringbuf256_is_empty(rb)) {
                uint8_t next = rb->data[rb->tail];
                if ((ch == '\r' && next == '\n') || (ch == '\n' && next == '\r')) {
                    ringbuf256_pop(rb, &next);
                }
            }
            break;
        }

        if (out_pos < (out_size - 1U)) {
            out[out_pos++] = (char)ch;
        }
    }

    out[out_pos] = '\0';
    return true;
}