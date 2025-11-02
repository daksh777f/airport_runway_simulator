#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAX_NAME 50

// Plane structure
typedef struct Plane {
    char flight_id[MAX_NAME];
    int fuel;           // Fuel remaining (1-10, lower = more urgent)
    int arrival_time;   // Time when plane requested runway
    int wait_time;      // Time spent waiting
    struct Plane* next;
} Plane;

// Priority Queue for planes
typedef struct {
    Plane* head;
    int count;
} PriorityQueue;

// Runway structure
typedef struct {
    int current_time;
    int landing_time;     // Time needed for landing (minutes)
    int takeoff_time;     // Time needed for takeoff (minutes)
    int is_busy;
    int busy_until;
    char current_operation[20];
} Runway;

// Statistics
typedef struct {
    int total_landed;
    int total_takeoff;
    int total_delays;
    int total_wait_time;
    int emergency_landings;
} Stats;

// Function prototypes
PriorityQueue* createQueue();
Plane* createPlane(char* id, int fuel, int arrival_time);
void enqueue(PriorityQueue* pq, Plane* plane);
Plane* dequeue(PriorityQueue* pq);
void displayQueue(PriorityQueue* pq, char* type);
void processRunway(Runway* runway, PriorityQueue* landing, PriorityQueue* takeoff, Stats* stats);
void displayStats(Stats* stats);
void freeQueue(PriorityQueue* pq);

// Create a new priority queue
PriorityQueue* createQueue() {
    PriorityQueue* pq = (PriorityQueue*)malloc(sizeof(PriorityQueue));
    pq->head = NULL;
    pq->count = 0;
    return pq;
}

// Create a new plane
Plane* createPlane(char* id, int fuel, int arrival_time) {
    Plane* plane = (Plane*)malloc(sizeof(Plane));
    strcpy(plane->flight_id, id);
    plane->fuel = fuel;
    plane->arrival_time = arrival_time;
    plane->wait_time = 0;
    plane->next = NULL;
    return plane;
}

// Enqueue with priority (lower fuel = higher priority for landing)
void enqueue(PriorityQueue* pq, Plane* plane) {
    if (pq->head == NULL || plane->fuel < pq->head->fuel) {
        plane->next = pq->head;
        pq->head = plane;
    } else {
        Plane* current = pq->head;
        while (current->next != NULL && current->next->fuel <= plane->fuel) {
            current = current->next;
        }
        plane->next = current->next;
        current->next = plane;
    }
    pq->count++;
}

// Dequeue (remove highest priority plane)
Plane* dequeue(PriorityQueue* pq) {
    if (pq->head == NULL) return NULL;
    
    Plane* plane = pq->head;
    pq->head = pq->head->next;
    pq->count--;
    return plane;
}

// Display queue contents
void displayQueue(PriorityQueue* pq, char* type) {
    printf("\n=== %s Queue ===\n", type);
    if (pq->head == NULL) {
        printf("Queue is empty.\n");
        return;
    }
    
    printf("%-15s %-10s %-15s %-10s\n", "Flight ID", "Fuel", "Arrival Time", "Wait Time");
    printf("--------------------------------------------------------\n");
    
    Plane* current = pq->head;
    while (current != NULL) {
        printf("%-15s %-10d %-15d %-10d\n", 
               current->flight_id, 
               current->fuel, 
               current->arrival_time,
               current->wait_time);
        current = current->next;
    }
    printf("Total planes in queue: %d\n", pq->count);
}

// Process runway operations
void processRunway(Runway* runway, PriorityQueue* landing, PriorityQueue* takeoff, Stats* stats) {
    // Check if runway is busy
    if (runway->is_busy && runway->current_time < runway->busy_until) {
        printf("\n[Time %d] Runway busy with %s until time %d\n", 
               runway->current_time, runway->current_operation, runway->busy_until);
        return;
    }
    
    runway->is_busy = 0;
    
    // Priority: Landing (especially low fuel) > Takeoff
    Plane* plane = NULL;
    
    // Check for emergency landings (fuel <= 3)
    Plane* current = landing->head;
    if (current != NULL && current->fuel <= 3) {
        plane = dequeue(landing);
        printf("\n[Time %d]  EMERGENCY LANDING: %s (Fuel: %d)\n", 
               runway->current_time, plane->flight_id, plane->fuel);
        stats->emergency_landings++;
        runway->is_busy = 1;
        runway->busy_until = runway->current_time + runway->landing_time;
        strcpy(runway->current_operation, "EMERGENCY LANDING");
    }
    // Normal landing
    else if (landing->head != NULL) {
        plane = dequeue(landing);
        printf("\n[Time %d]   LANDING: %s (Fuel: %d, Wait: %d min)\n", 
               runway->current_time, plane->flight_id, plane->fuel, plane->wait_time);
        runway->is_busy = 1;
        runway->busy_until = runway->current_time + runway->landing_time;
        strcpy(runway->current_operation, "LANDING");
        stats->total_landed++;
        stats->total_wait_time += plane->wait_time;
        if (plane->wait_time > 0) stats->total_delays++;
    }
    // Takeoff if no landings
    else if (takeoff->head != NULL) {
        plane = dequeue(takeoff);
        printf("\n[Time %d]  TAKEOFF: %s (Wait: %d min)\n", 
               runway->current_time, plane->flight_id, plane->wait_time);
        runway->is_busy = 1;
        runway->busy_until = runway->current_time + runway->takeoff_time;
        strcpy(runway->current_operation, "TAKEOFF");
        stats->total_takeoff++;
        stats->total_wait_time += plane->wait_time;
        if (plane->wait_time > 0) stats->total_delays++;
    } else {
        printf("\n[Time %d] Runway idle - no planes waiting\n", runway->current_time);
    }
    
    if (plane != NULL) {
        free(plane);
    }
}


void updateWaitTimes(PriorityQueue* landing, PriorityQueue* takeoff, int elapsed_time) {
    Plane* current = landing->head;
    while (current != NULL) {
        current->wait_time += elapsed_time;
        current = current->next;
    }
    
    current = takeoff->head;
    while (current != NULL) {
        current->wait_time += elapsed_time;
        current = current->next;
    }
}


void displayStats(Stats* stats) {
    printf("\n========== SIMULATION STATISTICS ==========\n");
    printf("Total Landings:          %d\n", stats->total_landed);
    printf("Total Takeoffs:          %d\n", stats->total_takeoff);
    printf("Emergency Landings:      %d\n", stats->emergency_landings);
    printf("Total Delays:            %d\n", stats->total_delays);
    printf("Total Wait Time:         %d minutes\n", stats->total_wait_time);
    
    int total_ops = stats->total_landed + stats->total_takeoff;
    if (total_ops > 0) {
        printf("Average Wait Time:       %.2f minutes\n", 
               (float)stats->total_wait_time / total_ops);
    }
    printf("===========================================\n");
}


void freeQueue(PriorityQueue* pq) {
    Plane* current = pq->head;
    while (current != NULL) {
        Plane* temp = current;
        current = current->next;
        free(temp);
    }
    free(pq);
}

// Main function
int main() {
    PriorityQueue* landing_queue = createQueue();
    PriorityQueue* takeoff_queue = createQueue();
    
    Runway runway;
    runway.current_time = 0;
    runway.landing_time = 5;  // 5 min for landing
    runway.takeoff_time = 3;  // 3 min for takeoff
    runway.is_busy = 0;
    runway.busy_until = 0;
    strcpy(runway.current_operation, "IDLE");
    
    Stats stats = {0, 0, 0, 0, 0};
    
    int choice;
    char flight_id[MAX_NAME];
    int fuel;
    
    printf("╔════════════════════════════════════════╗\n");
    printf("║   AIRPORT RUNWAY SIMULATOR             ║\n");
    printf("╚════════════════════════════════════════╝\n");
    
    while (1) {
        printf("\n------- MENU (Time: %d min) --------\n", runway.current_time);
        printf("1. Request Landing (Add to Landing Queue)\n");
        printf("2. Request Takeoff (Add to Takeoff Queue)\n");
        printf("3. Advance Time (Process Runway)\n");
        printf("4. View Landing Queue\n");
        printf("5. View Takeoff Queue\n");
        printf("6. View Statistics\n");
        printf("7. Auto-Simulate (10 time units)\n");
        printf("8. Exit\n");
        printf("___________________________\n");
        printf("Enter choice: ");
        scanf("%d", &choice);
        
        switch (choice) {
            case 1:
                printf("Enter Flight ID: ");
                scanf("%s", flight_id);
                printf("Enter Fuel Level (1-10, lower=urgent): ");
                scanf("%d", &fuel);
                if (fuel < 1) fuel = 1;
                if (fuel > 10) fuel = 10;
                enqueue(landing_queue, createPlane(flight_id, fuel, runway.current_time));
                printf(" %s added to landing queue (Fuel: %d)\n", flight_id, fuel);
                break;
                
            case 2:
                printf("Enter Flight ID: ");
                scanf("%s", flight_id);
                enqueue(takeoff_queue, createPlane(flight_id, 10, runway.current_time));
                printf(" %s added to takeoff queue\n", flight_id);
                break;
                
            case 3:
                processRunway(&runway, landing_queue, takeoff_queue, &stats);
                runway.current_time++;
                updateWaitTimes(landing_queue, takeoff_queue, 1);
                break;
                
            case 4:
                displayQueue(landing_queue, "LANDING");
                break;
                
            case 5:
                displayQueue(takeoff_queue, "TAKEOFF");
                break;
                
            case 6:
                displayStats(&stats);
                break;
                
            case 7:
                printf("\n AUTO-SIMULATING 10 TIME UNITS \n");
                for (int i = 0; i < 10; i++) {
                    processRunway(&runway, landing_queue, takeoff_queue, &stats);
                    runway.current_time++;
                    updateWaitTimes(landing_queue, takeoff_queue, 1);
                }
                printf("\n AUTO-SIMULATION COMPLETE ..\n");
                break;
                
            case 8:
                printf("\nSimulation ended.\n");
                displayStats(&stats);
                freeQueue(landing_queue);
                freeQueue(takeoff_queue);
                return 0;
                
            default:
                printf("Invalid choice. Try again.\n");
        }
    }
    
    return 0;
}