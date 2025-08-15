/*
This file is part of CanFestival, a library implementing CanOpen Stack.

Copyright (C): Edouard TISSERANT and Francis DUPIN

See COPYING file for copyrights details.

This library is free software; you can redistribute it and/or
modify it under the terms of the GNU Lesser General Public
License as published by the Free Software Foundation; either
version 2.1 of the License, or (at your option) any later version.

This library is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public
License along with this library; if not, write to the Free Software
Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
*/

#include <arpa/inet.h>
#include <errno.h>
#include <stddef.h> /* for NULL */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <unistd.h>

#include "can_driver.h"
#include "config.h"
#include "net/if.h"

struct can_zlg_frame {
  uint8_t len : 4;
  uint8_t : 2;
  uint8_t FF : 1;
  uint8_t RTR : 1;
  uint8_t id[4];
  uint8_t data[8];
};

static void construct_can_zlg_frame(struct can_zlg_frame *frame,
                                    const Message *m) {
  frame->len = m->len;
  frame->FF = 0;
  frame->RTR = m->rtr;
  frame->id[0] = (m->cob_id >> 24) & 0xFF;
  frame->id[1] = (m->cob_id >> 16) & 0xFF;
  frame->id[2] = (m->cob_id >> 8) & 0xFF;
  frame->id[3] = m->cob_id & 0xFF;
  memcpy(frame->data, m->data, m->len);
}

static void deconstruct_can_zlg_frame(const struct can_zlg_frame *frame,
                                      Message *m) {
  m->cob_id = (frame->id[0] << 24) | (frame->id[1] << 16) |
              (frame->id[2] << 8) | frame->id[3];
  m->len = frame->len;
  m->rtr = frame->RTR;
  memcpy(m->data, frame->data, m->len);
}

/*********functions which permit to communicate with the board****************/
UNS8 canReceive_driver(CAN_HANDLE fd0, Message *m) {
  int res = 0;
  struct can_zlg_frame frame;

  while (res <= 0) {
    res = recv(*(int *)fd0, &frame, sizeof(frame), 0);
    if (res < 0) {
      if (errno == EBADF) {
        /* this will exit recieve loop */
        return 1;
      } else if (errno == EINTR)
        continue; /* retry immediatly */
      else {
        /* print error and retry after 20ms, arbitrary */
        fprintf(stderr, "Recv failed: %s\n", strerror(errno));
        usleep(20000);
        continue;
      }
    } else if (res == 0) {
      /* this will exit recieve loop */
      return 1;
    }
  }

  deconstruct_can_zlg_frame((struct can_zlg_frame *)&frame, m);
  return 0;
}

/***************************************************************************/
UNS8 canSend_driver(CAN_HANDLE fd0, Message const *m) {
  int res;
  struct can_zlg_frame frame;
  construct_can_zlg_frame(&frame, m);
  res = send(*(int *)fd0, &frame, sizeof(frame), 0);
  if (res <= 0) {
    fprintf(stderr, "Send failed: %s\n", strerror(errno));
    return 1;
  }

  return 0;
}

/***************************************************************************/

UNS8 canChangeBaudRate_driver(CAN_HANDLE fd, char *baud) {
  printf("canChangeBaudRate not yet supported by this driver\n");
  return 0;
}

static int __fd;
/***************************************************************************/
CAN_HANDLE
canOpen_driver(s_BOARD *board) {
  // create a tcp socket
  int sock = socket(AF_INET, SOCK_STREAM, 0);

  if (sock < 0) {
    return NULL;
  }

  // 创建,填充,绑定地址结构
  struct sockaddr_in addr;
  memset(&addr, 0, sizeof(struct sockaddr_in));
  addr.sin_family = AF_INET;
  addr.sin_port = htons(4001);
  inet_aton(board->busname, &addr.sin_addr);

  // 连接服务器
  if (connect(sock, (struct sockaddr *)&addr, sizeof(struct sockaddr)) < 0) {
    return NULL;
  }

  printf("Connect success %s\n", board->busname);

  __fd = sock;
  return &__fd;
}

/***************************************************************************/
int canClose_driver(CAN_HANDLE fd0) {
  if (fd0) {
    shutdown(*(int *)fd0, SHUT_RDWR);
    close(*(int *)fd0);
    fd0 = NULL;
  }
  return 0;
}
