struct mutex {
  int locked;
};

void mutex_lock(struct mutex *m);
void mutex_unlock(struct mutex *m);