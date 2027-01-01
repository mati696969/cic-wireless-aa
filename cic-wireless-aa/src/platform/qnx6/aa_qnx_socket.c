#include "aa_qnx_socket.h"

#include <errno.h>
#include <unistd.h>

static long qnx_socket_read(void *context, uint8_t *dst, size_t capacity)
{
    struct aa_qnx_socket *s = (struct aa_qnx_socket *)context;
    ssize_t n;
    if (!s || s->fd < 0 || !dst) return -1;
    n = read(s->fd, dst, capacity);
    if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR))
        return AA_TCP_IO_AGAIN;
    return (long)n;
}

static long qnx_socket_write(void *context, const uint8_t *src, size_t length)
{
    struct aa_qnx_socket *s = (struct aa_qnx_socket *)context;
    ssize_t n;
    if (!s || s->fd < 0 || (!src && length)) return -1;
    n = write(s->fd, src, length);
    if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR))
        return AA_TCP_IO_AGAIN;
    return (long)n;
}

static void qnx_socket_close(void *context)
{
    struct aa_qnx_socket *s = (struct aa_qnx_socket *)context;
    if (!s || s->fd < 0) return;
    (void)close(s->fd);
    s->fd = -1;
}

int aa_qnx_socket_attach(struct aa_qnx_socket *socket_context, int connected_fd,
                         struct aa_tcp_ops *ops)
{
    if (!socket_context || !ops || connected_fd < 0) return AA_TCP_EINVAL;
    socket_context->fd = connected_fd;
    ops->read = qnx_socket_read;
    ops->write = qnx_socket_write;
    ops->close = qnx_socket_close;
    return AA_TCP_OK;
}
