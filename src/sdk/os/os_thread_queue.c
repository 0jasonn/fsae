#include "sdk/os/os_thread.h"
#include "sdk/os/os_mutex.h"

// Thread wait queues (sorted by priority, linked through the thread record) and the scheduler thread list.

// Puts thread into the wait queue by priority; does nothing if it is already there.
void OSi_InsertLinkToQueue(OsThreadQueue *queue, OsThread *thread) {
    OsThread *cur = queue->head;
    while (cur != NULL && cur->priority <= thread->priority) {
        if (cur == thread) {
            return;
        }
        cur = cur->linkNext;
    }
    if (cur == NULL) {
        OsThread *tail = queue->tail;
        if (tail == NULL) {
            queue->head = thread;
        } else {
            tail->linkNext = thread;
        }
        thread->linkPrev = tail;
        thread->linkNext = NULL;
        queue->tail = thread;
    } else {
        OsThread *prev = cur->linkPrev;
        if (prev == NULL) {
            queue->head = thread;
        } else {
            prev->linkNext = thread;
        }
        thread->linkPrev = prev;
        thread->linkNext = cur;
        cur->linkPrev = thread;
    }
}

// Takes the first thread off the wait queue and returns it (NULL if empty).
OsThread *OSi_RemoveLinkFromQueue(OsThreadQueue *queue) {
    OsThread *thread = queue->head;
    if (thread != NULL) {
        OsThread *next = thread->linkNext;
        queue->head = next;
        if (next != NULL) {
            next->linkPrev = NULL;
        } else {
            queue->tail = NULL;
            thread->link = NULL;
        }
    }
    return thread;
}

// Takes thread off the wait queue; returns it, or NULL if it was not in the queue.
OsThread *OSi_RemoveSpecifiedLinkFromQueue(OsThreadQueue *queue, OsThread *thread) {
    OsThread *cur;
    OsThread *next;
    OsThread *head;
    OsThread *prev;
    head = queue->head;
    cur = head;
    while (cur != NULL) {
        next = cur->linkNext;
        if (cur == thread) {
            prev = cur->linkPrev;
            if (head == cur) {
                queue->head = next;
            } else {
                prev->linkNext = next;
            }
            if (queue->tail == cur) {
                queue->tail = prev;
            } else {
                next->linkPrev = prev;
            }
            break;
        }
        cur = next;
    }
    return cur;
}

// Takes the first mutex off the list and returns it (NULL if empty).
OsMutex *OSi_RemoveMutexLinkFromQueue(OsMutexQueue *queue) {
    OsMutex *mutex = queue->head;
    if (mutex != NULL) {
        OsMutex *next = mutex->next;
        queue->head = next;
        if (next != NULL) {
            next->prev = NULL;
        } else {
            queue->tail = NULL;
        }
    }
    return mutex;
}

// Puts thread into the scheduler's thread list by priority.
void OSi_InsertThreadToList(OsThread *thread) {
    OsThread *cur;
    OsThread *prev;
    OsThread *first;
    prev = NULL;
    first = osThreadState.list;
    cur = first;
    while (cur != NULL && cur->priority < thread->priority) {
        prev = cur;
        cur = cur->next;
    }
    if (prev == NULL) {
        thread->next = first;
        osThreadState.list = thread;
    } else {
        thread->next = prev->next;
        prev->next = thread;
    }
}

// Takes thread out of the scheduler's thread list.
void OSi_RemoveThreadFromList(OsThread *thread) {
    OsThread *prev = NULL;
    OsThread *cur = osThreadState.list;
    while (cur != NULL && cur != thread) {
        prev = cur;
        cur = cur->next;
    }
    if (prev == NULL) {
        osThreadState.list = thread->next;
    } else {
        prev->next = thread->next;
    }
}
