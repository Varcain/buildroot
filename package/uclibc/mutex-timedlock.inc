  case PTHREAD_MUTEX_ADAPTIVE_NP:
  case PTHREAD_MUTEX_RECURSIVE_NP:
    /* These kinds use ordinary locks, incompatible with the alternate
       timed wait queue.  Try immediately even if the deadline has passed. */
    while ((res = __pthread_mutex_trylock (mutex)) == EBUSY)
      {
        struct timespec now, delay = { 0, SPIN_SLEEP_DURATION };
        long remaining;

        if (clock_gettime (CLOCK_REALTIME, &now) != 0)
          return errno;
        if (now.tv_sec > abstime->tv_sec)
          return ETIMEDOUT;

        /* Only the same or following second can shorten the sleep.
           The strict comparison guards the addition at maximum time_t. */
        remaining = abstime->tv_nsec - now.tv_nsec;
        if (now.tv_sec < abstime->tv_sec)
          {
            if (now.tv_sec + 1 == abstime->tv_sec)
              remaining += 1000000000L;
            else
              remaining = SPIN_SLEEP_DURATION;
          }
        if (remaining <= 0)
          return ETIMEDOUT;
        if (remaining < delay.tv_nsec)
          delay.tv_nsec = remaining;

        /* LinuxThreads clock_nanosleep handles time64 without the
           cancellation point in its nanosleep wrapper. */
        res = clock_nanosleep (CLOCK_REALTIME, 0, &delay, NULL);
        if (res != 0 && res != EINTR)
          return res;
        if (clock_gettime (CLOCK_REALTIME, &now) != 0)
          return errno;
        if (now.tv_sec > abstime->tv_sec
            || (now.tv_sec == abstime->tv_sec && now.tv_nsec >= abstime->tv_nsec))
          return ETIMEDOUT;
      }
    return res;
