#include "types.h"
#include "riscv.h"
#include "defs.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "proc.h"
#include "vm.h"

uint64
sys_exit(void)
{
  int n;
  argint(0, &n);
  kexit(n);
  return 0;  // not reached
}

uint64
sys_getpid(void)
{
  return myproc()->pid;
}

uint64
sys_fork(void)
{
  return kfork();
}

uint64
sys_wait(void)
{
  uint64 p;
  argaddr(0, &p);
  return kwait(p);
}

uint64
sys_sbrk(void)
{
  uint64 addr;
  int t;
  int n;

  argint(0, &n);
  argint(1, &t);
  addr = myproc()->sz;

  if(t == SBRK_EAGER || n < 0) {
    if(growproc(n) < 0) {
      return -1;
    }
  } else {
    // Lazily allocate memory for this process: increase its memory
    // size but don't allocate memory. If the processes uses the
    // memory, vmfault() will allocate it.
    if(addr + n < addr)
      return -1;
    myproc()->sz += n;
  }
  return addr;
}

uint64
sys_pause(void)
{
  int n;
  uint ticks0;

  argint(0, &n);
  if(n < 0)
    n = 0;
  acquire(&tickslock);
  ticks0 = ticks;
  while(ticks - ticks0 < n){
    if(killed(myproc())){
      release(&tickslock);
      return -1;
    }
    sleep(&ticks, &tickslock);
  }
  release(&tickslock);
  return 0;
}

uint64
sys_kill(void)
{
  int pid;

  argint(0, &pid);
  return kkill(pid);
}

// return how many clock tick interrupts have occurred
// since start.
uint64
sys_uptime(void)
{
  uint xticks;

  acquire(&tickslock);
  xticks = ticks;
  release(&tickslock);
  return xticks;
}

uint64
sys_interpose(void)
{
  int mask;
  char path[256];
  argint(0, &mask);
  if(argstr(1, path, sizeof(path)) < 0)
    return -1;
  struct proc *p = myproc();
  p->interpose_mask = mask;
  safestrcpy(p->allowed_path, path, sizeof(p->allowed_path));
  return 0;
}

uint64
sys_vuln(void)
{
    char buf[128];
    uint64 user_buf;
    int len;

    argaddr(0, &user_buf);
    argint(1, &len);

    copyin(myproc()->pagetable, buf, user_buf, len);
    return 0;
}


uint64
sys_getsecret(void)
{
    uint64 user_buf;
    int sz;

    argaddr(0, &user_buf);
    argint(1, &sz);

    struct proc *p = myproc();
    if(copyout(p->pagetable, user_buf, p->secret_buf, sz) < 0){
        return -1;
    }
    return 0;
}

uint64
sys_secret_write(void)
{
    uint64 user_str;
    argaddr(0, &user_str);
    struct proc *p = myproc();
    copyinstr(p->pagetable, p->secret_buf, user_str, sizeof(p->secret_buf));
    return 0;
}
