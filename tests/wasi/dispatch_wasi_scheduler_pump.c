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
 * The host scheduler callback must return without running Dispatch (see
 * private/private.h). A drain inside the callback would run the work that
 * the poking dispatch_async just recorded, on the dispatch_async stack. So
 * dispatch_main() inside the callback must crash with the named diagnostic
 * before the block runs. This is a crash test: it prints a marker before
 * the call, and a call that returns is a failure.
 * dispatch_wasi_scheduler_no_pump.c pins the control case: calls that do
 * not drain.
 */
#include <dispatch/dispatch.h>
#include <dispatch/private.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

static bool submitting;
static int schedule_calls;

static void
schedule_host_turn(void *context)
{
	(void)context;
	if (schedule_calls++) return;
	puts("scheduler callback entered");
	fflush(stdout);
	dispatch_main();
}

int
main(void)
{
	dispatch_queue_t global = dispatch_get_global_queue(
			DISPATCH_QUEUE_PRIORITY_DEFAULT, 0);
	_dispatch_wasi_event_loop_set_scheduler(schedule_host_turn, NULL);
	dispatch_block_t block = ^{
		if (submitting) {
			puts("FAIL: block ran inside the scheduler callback");
			fflush(stdout);
			exit(1);
		}
		exit(1);
	};
	submitting = true;
	dispatch_async(global, block);
	submitting = false;
	puts("FAIL: the scheduler callback returned");
	return 1;
}
