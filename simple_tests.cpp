#include <iostream>
#include <vector> 
#include <climits> 

using namespace std;

// process struct
struct Process 
{
    int pid; 
    int arrivalTime; // time when process arrives in ready queue
    int burstTime; // total CPU time needed
    int remainingTime; // CPU time still needed (and it decrements as process is being executed)
    int completionTime; // time when process finishes execution
    int firstStartTime; // time first scheduled (set to -1 if not yet started)
    int turnAroundTime; // total time in system
    int waitingTime; // time spent waiting for CPU
    int responseTime; // delay until first CPU access
};


int simulate_preemptive_sjf(vector<Process> &procs) 
{
    int n = procs.size();
    int currentTime = 0; // simulated clock
    vector<bool> completed(n, false); // to track which processes are done
    int completedCount = 0; // count of finished processes

    // Continue until all n processes have completed
    while (completedCount < n) 
    {
        int shortestIdx = -1; // index of process to execute
        int shortestTime = INT_MAX; // shortest remaining time found

        // find the ready process with shortest remaining time
        for (int i = 0; i < n; ++i) 
        {
            if (!completed[i] && procs[i].arrivalTime <= currentTime) 
            // A process is "ready" if it has arrived (arrivalTime <= currentTime) and it hasn't finished (!completed[i])
            {
                if (procs[i].remainingTime < shortestTime) 
                {
                    shortestTime = procs[i].remainingTime;
                    shortestIdx = i; // the process to run next
                }
            }
        }

        // if no process is ready (arrival gap)
        if (shortestIdx == -1) 
        {
            // no ready process -> jump CPU time forward to the next arrival
            int earliest = INT_MAX;
            for (int i = 0; i < n; ++i) 
            {
                if (!completed[i]) 
                {  // find earliest arrival among remaining processes
                    earliest = min(earliest, procs[i].arrivalTime);
                }
            }
            currentTime = earliest; // jump to next arrival time
            continue; // re-check which process is ready
        }

        // record response time (delay until first CPU access)
        if (procs[shortestIdx].firstStartTime == -1) 
        {
            procs[shortestIdx].firstStartTime = currentTime;
            procs[shortestIdx].responseTime = procs[shortestIdx].firstStartTime - procs[shortestIdx].arrivalTime;
        }

        // execute selected process for 1 time unit
        procs[shortestIdx].remainingTime--; // decrement remaining work
        currentTime++; // advance simulation clk

        // check if this process is now complete
        if (procs[shortestIdx].remainingTime == 0) 
        {
            completed[shortestIdx] = true;
            procs[shortestIdx].completionTime = currentTime;
            
            // calculate metrics
            // turnaround time = completion time - arrival time
            procs[shortestIdx].turnAroundTime = procs[shortestIdx].completionTime - procs[shortestIdx].arrivalTime;
            
            // waiting time = turnaround time - burst time
            procs[shortestIdx].waitingTime = procs[shortestIdx].turnAroundTime - procs[shortestIdx].burstTime;
            
            completedCount++; // increment count of finished processes
        }
    }

    return currentTime;  // return total execution time
}


 void run_simple_tests() 
 {
    // int pid; 
    // int arrivalTime; // time when process arrives in ready queue
    // int burstTime; // total CPU time needed
    // int remainingTime; // CPU time still needed (and it decrements as process is being executed)
    // int completionTime; // time when process finishes execution
    // int firstStartTime; // time first scheduled (set to -1 if not yet started)
    // int turnAroundTime; // total time in system
    // int waitingTime; // time spent waiting for CPU
    // int responseTime; // delay until first CPU access

    cout << "\n simple tests: \n";

    // test 1
    {
        cout << "\nTest 1: No Preemption\n";
        vector<Process> p = 
        {
            {1,0,8,8,-1,-1,0,0,0},
            {2,10,5,5,-1,-1,0,0,0}
        };
        simulate_preemptive_sjf(p);
        for (auto &x : p) 
        {
            cout << "pid " << x.pid << ": Completion Time = " << x.completionTime
                 << " Turnaround Time = " << x.turnAroundTime
                 << " Waiting Time = " << x.waitingTime
                 << " Response Time = " << x.responseTime << "\n";
        }
    }

    // test 2
    {
        cout << "\nTest 2: Preemption Expected\n";
        vector<Process> p = 
        {
            {1,0,5,5,-1,-1,0,0,0},
            {2,2,1,1,-1,-1,0,0,0}
        };
        simulate_preemptive_sjf(p);
        for (auto &x : p) 
        {
            cout << "pid " << x.pid << ": Completion Time = " << x.completionTime
                 << " Turnaround Time = " << x.turnAroundTime
                 << " Waiting Time = " << x.waitingTime
                 << " Response Time = " << x.responseTime << "\n";
        }
    }

    // test 3
    {
        cout << "\nTest 3: Multiple Arrivals\n";
        vector<Process> p = 
        {
            {1,0,7,7,-1,-1,0,0,0},
            {2,0,3,3,-1,-1,0,0,0},
            {3,0,2,2,-1,-1,0,0,0}
        };
        simulate_preemptive_sjf(p);
        for (auto &x : p) 
        {
            cout << "pid " << x.pid << ": Completion Time = " << x.completionTime
                 << " Turnaround Time = " << x.turnAroundTime
                 << " Waiting Time = " << x.waitingTime
                 << " Response Time = " << x.responseTime << "\n";
        }
    }
}

int main() 
{
    run_simple_tests();
    return 0;  
}
