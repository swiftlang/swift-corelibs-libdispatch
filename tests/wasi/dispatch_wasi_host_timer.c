/*
 * This source file is part of the Swift.org open source project
 *
 * Copyright (c) 2026 Apple Inc. and the Swift project authors
 *
 * Licensed under Apache License v2.0 with Runtime Library Exception
 *
 * See https://swift.org/LICENSE.txt for license information
 * See https://swift.org/CONTRIBUTORS.txt for the list of Swift project authors
 *
 */

/*
 * A host event loop owns one timeout for all Dispatch timers. It reads
 * _dispatch_wasi_event_loop_next_timer_delay() after each perform call, and
 * calls perform again when that delay ends. Work and timers from before the
 * scheduler registration get one host turn at registration.
 */
#include <dispatch/dispatch.h>
#include <dispatch/private.h>
#include <stdbool.h>
#include <time.h>

#include <bsdtests.h>
#include "dispatch_test.h"

// Long enough that a loaded machine reaches the early checks in time.
#define TIMER_DELAY_NS ((int64_t)(250 * NSEC_PER_MSEC))

static long turns;
static long fired;

static void
count_turn(void *context)
{
	(void)context;
	turns++;
}

static void
timer_fired(void *context)
{
	(void)context;
	fired++;
}

int
main(void)
{
	dispatch_test_start("Dispatch WASI Host Timer");

	test_long("no timer is armed", (long)
			_dispatch_wasi_event_loop_next_timer_delay(), -1);

	dispatch_after_f(dispatch_time(DISPATCH_TIME_NOW, TIMER_DELAY_NS),
			dispatch_get_global_queue(DISPATCH_QUEUE_PRIORITY_DEFAULT, 0),
			NULL, timer_fired);
	test_long("no host turn before registration", turns, 0);
	_dispatch_wasi_event_loop_set_scheduler(count_turn, NULL);
	test_long("registration requests one host turn", turns, 1);

	// The host turn arms the timer. 64 steps is more than that needs.
	bool more = _dispatch_wasi_event_loop_perform(64, true);
	test_long("the turn leaves no runnable work", more, 0);
	test_long("the timer does not fire early", fired, 0);
	int64_t delay = _dispatch_wasi_event_loop_next_timer_delay();
	test_long("the delay is positive", delay > 0, 1);
	test_long("the delay is not longer than the timer",
			delay <= TIMER_DELAY_NS, 1);

	// Stand in for the host timeout.
	while ((delay = _dispatch_wasi_event_loop_next_timer_delay()) > 0) {
		struct timespec ts = { .tv_nsec = (long)delay };
		(void)clock_nanosleep(CLOCK_MONOTONIC, 0, &ts, NULL);
	}
	test_long("a due timer has no delay", (long)delay, 0);

	// The host timeout consumes no scheduled turn. One perform call with a
	// large budget fires the timer and runs its handler.
	turns = 0;
	more = _dispatch_wasi_event_loop_perform(64, false);
	test_long("the host timeout fires the timer", fired, 1);
	test_long("no work remains", more, 0);
	test_long("the host timeout requests no turn", turns, 0);
	test_long("no timer stays armed", (long)
			_dispatch_wasi_event_loop_next_timer_delay(), -1);

	test_stop();
	return 0;
}
