/* File: ui.c
 * Module 4 (Bissam Ali)
 * Purpose: Terminal interface and live status placeholder.
 * OS concepts used: display synchronization and terminal UI.
 * Important functions: ui_init, ui_draw_live, ui_shutdown.
 */
#include "ui.h"

void ui_init(void) {}
void ui_shutdown(void) {}
void ui_show_banner(void) {}
void ui_show_menu(void) {}
void ui_draw_live(Elevator *elevators, int elevator_count,
                  RequestQueue *queue, Scheduler *scheduler,
                  int served, double average_wait)
{
    (void)elevators; (void)elevator_count; (void)queue;
    (void)scheduler; (void)served; (void)average_wait;
}
void ui_add_event(const char *text, RequestPriority priority) { (void)text; (void)priority; }

