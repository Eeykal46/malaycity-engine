// C++, platform/shared/oswrapper/os_thread.inl, semua platform. Sebahagian daripada os_wrapper.inl (unity build).
// Thread game: tiada JNI. Stack sekurang-kurangnya MC_STACK_THREAD_MIN, dan setiap thread dapat tindanan isyarat ganti
// supaya crash stack penuh pun masuk log.

// Stack thread game paling kecil: lalai pthread bionic Android ~1 MiB, Darwin 512 KiB
#define MC_STACK_THREAD_MIN (1024 * 1024)

struct ThreadStart
{
    void *(*routine)(void *);
    void *arg;
};

static void *RunThread(void *data)
{
    ThreadStart start = *(ThreadStart *)data;
    free(data);
    mc_catch_crash_thread();
    void *ret = start.routine(start.arg);
    mc_log("thread ended");
    return ret;
}

int NVThreadSpawnJNIThread(pthread_t *thread, const pthread_attr_t *attr, const char *name,
                           void *(*start_routine)(void *), void *arg)
{
    pthread_attr_t attrs;
    pthread_attr_init(&attrs);
    size_t stackSize = 0;
    if (attr)
    {
        int detach;
        sched_param param;
        if (pthread_attr_getdetachstate(attr, &detach) == 0)
            pthread_attr_setdetachstate(&attrs, detach);
        if (pthread_attr_getschedparam(attr, &param) == 0)
            pthread_attr_setschedparam(&attrs, &param);
        pthread_attr_getstacksize(attr, &stackSize);
    }
    pthread_attr_setstacksize(&attrs, SDL_max(stackSize, (size_t)MC_STACK_THREAD_MIN));

    size_t finalStack = 0;
    pthread_attr_getstacksize(&attrs, &finalStack);
    mc_log("new thread: %s (stack %zu KiB)", name ? name : "?", finalStack / 1024);
    ThreadStart *start = (ThreadStart *)malloc(sizeof(ThreadStart));
    start->routine = start_routine;
    start->arg = arg;
    int ret = pthread_create(thread, &attrs, RunThread, start);
    if (ret != 0)
    {
        free(start);
        mc_log("pthread_create %s failed: %d", name ? name : "?", ret);
    }
    pthread_attr_destroy(&attrs);
    return ret;
}
