#include "kernel/types.h"
#include "user/user.h"
#include "user/uthread.h"

struct context {
  uint64 ra;
  uint64 sp;
  uint64 s0;
  uint64 s1;
  uint64 s2;
  uint64 s3;
  uint64 s4;
  uint64 s5;
  uint64 s6;
  uint64 s7;
  uint64 s8;
  uint64 s9;
  uint64 s10;
  uint64 s11;
};

#define MAX_THREADS 8
#define STACK_SIZE  8192

struct thread {
  enum thread_state state;
  struct context context;
  void (*fn)(void *);
  void *arg;
  char *stack;
};

enum thread_state { 
    FREE, RUNNING, RUNNABLE, EXITED 
};

struct thread threads[MAX_THREADS];
struct thread *currentThread;

void thread_init(void){
  for (int i = 0; i < MAX_THREADS; i++){
    threads[i].state = FREE;
  }

  currentThread = &threads[0];
  currentThread->state = RUNNING;
}

int thread_create(void (*fn)(void *), void *arg){
  for (int i = 1; i < MAX_THREADS; i++){
    if (threads[i].state == FREE) {
      struct thread *tempThread = &threads[i];
      memset(&tempThread->context, 0, sizeof(tempThread->context));
      tempThread->fn = fn;
      tempThread->arg = arg;
      tempThread->context.ra = (uint64)threadStart;
      tempThread->context.sp = ((uint64)(tempThread->stack + STACK_SIZE)) & ~15UL;
      tempThread->state = RUNNABLE;
      return i;
    }
  }

  return -1;
}

void
threadStart(void)
{
  currentThread->fn(currentThread->arg);
  thread_exit();
}

void thread_yield(void){
  int old = currentThread;

  for (int i = 1; i < MAX_THREADS; i++) {
    int next = (old + i) % MAX_THREADS;
    if (threads[next].state == RUNNABLE) {
      threads[old].state = RUNNABLE;
      threads[next].state = RUNNING;
      currentThread = next;
      thread_switch(&threads[old].context, &threads[next].context);
      return;
    }
  }
}

void thread_exit(void){
  currentThread->state = EXITED;
  thread_yield();

  while (1)
    ;
}

int thread_join(int tid){
  if (tid <= 0 || tid >= MAX_THREADS || tid == currentThread - threads)
    return -1;

  if (threads[tid].state == FREE)
    return -1;

  while (threads[tid].state != EXITED)
    thread_yield();

  threads[tid].state = FREE;
  return 0;
}

int thread_self(void){
  return currentThread - threads;
}

void mutexLock(struct mutex *m){
  while (__sync_lock_test_and_set(&m->locked, 1) != 0)
    thread_yield();
}

void mutexUnlock(struct mutex *m){
  __sync_lock_release(&m->locked);
}