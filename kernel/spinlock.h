// Mutual exclusion lock.
struct spinlock {
  uint locked;       // Is the lock held?

  // For debugging:
  char *name;        // Name of lock.
  struct cpu *cpu;   // The cpu holding the lock.
#ifdef LAB_LOCK
  int nts;
  int n;
#endif
};

#ifdef LAB_LOCK
// Reader-writer lock.
struct rwspinlock {
  struct spinlock lock;    // 保护下列参数
  int nreaders;            // 占有锁的读者
  int nwriters;            // 是否有写者
  int npending_writers;    // 等待中的写者数量
};
#endif
