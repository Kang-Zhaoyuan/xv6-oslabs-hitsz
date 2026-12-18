#include "kernel/types.h"
#include "kernel/fcntl.h"
#include "user/user.h"

#include "ai_student_impl.h"

// state[4..7]: child pid, command pipe, result pipe, pending/ready state.
/*

归纳一下 state 数组的含义：
state[0]: 是否开启 prefetch 模式，0 表示未开启，1 表示已开启。
state[1]: 文件描述符，用于读写 kv 数据。
state[2]: 下一个要写入/读取的请求编号。
state[3]: 阶段，0 表示未开始，1 表示写入中，2 表示写入完成，3 表示读取中。
state[4]: 子进程的 pid，用于 prefetch 模式。
state[5]: 命令管道，用于向子进程发送请求编号。
state[6]: 结果管道，用于从子进程接收状态和 kv 数据。
state[7]: 待处理/已准备状态，0 表示无待处理请求，1 表示有待处理请求，2 表示请求已准备好，可以读取 kv 数据。
*/
static int
transfer(int fd, void *buffer, int length, int writing)
{
  char *p = buffer;
  while(length > 0) {
    int n = writing ? write(fd, p, length) : read(fd, p, length);
    if(n <= 0)
      return -1;
    p += n;
    length -= n;
  }
  return 0;
}

static void
prefetch_worker(struct ai_session *session, int commands, int results)
{
  struct kv_entry kv[AI_KV_TOKENS];
  struct ai_io io = {0};
  char name[AI_STREAM_NAME_LEN];
  int request;

  close(session->state[1]);
  ai_student_kv_name(name, session->worker);
  session->state[1] = open(name, O_RDONLY); // 断开文件描述符并且自己重新打开
  while(transfer(commands, &request, sizeof(request), 0) == 0) {
    // transfer ( 管子，内存地址，字节数量，方向 )，如果 transfer 返回 0，说明成功读取了 request
    int status = ai_student_kv_restore(session, request, kv, &io);
    if(transfer(results, &status, sizeof(status), 1) < 0 || status < 0 ||
       transfer(results, kv, sizeof(kv), 1) < 0)
      break;
  }
  if(session->state[1] >= 0)
    close(session->state[1]);
  close(commands);
  close(results);
  exit(0);
}

int
ai_student_prefetch_begin(struct ai_session *session)
// first call to prefetch, must be called after ai_student_kv_begin and before any kv_store/kv_restore calls
{
  int commands[2], results[2];
  if(session->state[3] != 3 || session->state[2] != 0 || session->state[4] != 0)
    return -1;
  // KV 已经开始准备好读了，但是还没开始读，还没有开启自己的 prefetch 模式，那就开启一手
  if(pipe(commands) < 0)
    return -1;
  if(pipe(results) < 0) {
    close(commands[0]);
    close(commands[1]);
    return -1;
  }
  int pid = fork();
  if(pid == 0) {
    close(commands[1]);
    close(results[0]);
    prefetch_worker(session, commands[0], results[1]);
  }
  close(commands[0]);
  close(results[1]);
  if(pid < 0) {
    close(commands[1]);
    close(results[0]);
    return -1;
  }
  session->state[4] = pid;
  session->state[5] = commands[1];
  session->state[6] = results[0];
  session->state[7] = 0;
  return 0;
}

int
ai_student_prefetch_next(struct ai_session *session, int request)
{
  if(session->state[4] <= 0 || session->state[7] != 0 ||
     request < 0 || request >= session->requests || request != session->state[2])
     // state[4] 保存着“助手”的PID
     // state[7] 保存着“助手”的状态，也就是实验报告图2中的助手的状态
    return -1;
  if(transfer(session->state[5], &request, sizeof(request), 1) < 0)
  // transfer ( 管子，内存地址，字节数量，方向 )，如果 transfer 返回 0，说明成功读取了 request
    return -1;
  session->state[7] = 1;
  return 0;
}

int
ai_student_prefetch_wait(struct ai_session *session, int request)
{
  int status;
  if(session->state[4] <= 0 || session->state[7] != 1 ||
     request != session->state[2])
    return -1;
  if(transfer(session->state[6], &status, sizeof(status), 0) < 0 || status < 0)
    // status 相当于助手返回的状态，0 表示不赖，否则说明出错了 
    return -1;
  session->state[7] = 2;
  return 0;
}

int
ai_student_prefetch_restore(struct ai_session *session, int request,
                            struct kv_entry *kv, struct ai_io *io)
{
  if(session->state[4] <= 0 || session->state[7] != 2 ||
     request < 0 || request >= session->requests || request != session->state[2])
    return -1;
  if(transfer(session->state[6], kv, AI_KV_FILE_BYTES, 0) < 0)
    return -1;
  session->state[2]++;
  session->state[7] = 0;
  // 现在，可以继续调用 ai_student_prefetch_next 来请求下一个 kv 数据了
  io->kv_read_bytes += AI_KV_FILE_BYTES;
  return 0;
}

void
ai_student_prefetch_end(struct ai_session *session)
{
  if(session->state[4] > 0) {
    close(session->state[5]);
    close(session->state[6]);
    wait(0);
    session->state[4] = 0;
  }
}
