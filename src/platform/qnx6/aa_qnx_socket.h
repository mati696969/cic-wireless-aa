#ifndef CIC_AA_QNX_SOCKET_H
#define CIC_AA_QNX_SOCKET_H

#include "net/aa_tcp_transport.h"

/* Wrap an already-connected QNX TCP socket descriptor. Ownership transfers
 * to this adapter; aa_tcp_transport_close() will close it. */
struct aa_qnx_socket {
    int fd;
};

int aa_qnx_socket_attach(struct aa_qnx_socket *socket_context, int connected_fd,
                         struct aa_tcp_ops *ops);

#endif
