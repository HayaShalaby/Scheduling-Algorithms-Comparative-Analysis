#include <iostream>
#include <vector> 
#include <algorithm>
#include <fstream> 
#include <random> // for random number generation (for exponential distribution)
#include <cmath> 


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


double simulate_preemptive_sjf(vector<Process> &procs) 
{
    int n = procs.size();
    double currentTime = 0; // simulated clock
    vector<bool> completed(n, false); // to track which processes are done
    int completedCount = 0; // count of finished processes

    // Continue until all n processes have completed
    while (completedCount < n) 
    {
        int shortestIdx = -1; // index of process to execute
        double shortestTime = numeric_limits<double>::max(); // shortest remaining time found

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
            double earliest = numeric_limits<double>::max();
            for (int i = 0; i < n; ++i) 
            {
                if (!completed[i]) 
                {  // find earliest arrival among remaining processes
                    earliest = std::min<double>(earliest, procs[i].arrivalTime);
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


void compute_averages(const vector<Process>& procs, double &avgTurnAroundTime, double &avgWaitingTime, double &avgResponseTime) 
{
    int n = procs.size();
    double sumTurnAroundTime = 0, sumWaitingTime = 0, sumResponseTime = 0;
    
    // sum all metrics across all processes
    for (auto &p : procs) 
    {
        sumTurnAroundTime += p.turnAroundTime;
        sumWaitingTime += p.waitingTime;
        sumResponseTime += p.responseTime;
    }
    
    // calculate averages by dividing by number of processes
    avgTurnAroundTime = sumTurnAroundTime / n;
    avgWaitingTime  = sumWaitingTime / n;
    avgResponseTime  = sumResponseTime / n;
}



int main() 
{
    ios::sync_with_stdio(false);
    cin.tie(nullptr);


    // vary numProcesses
    vector<int> processCounts = {0, 100, 200, 300, 400, 500, 600, 700, 800, 900, 1000, 1100, 1200, 1300, 1400, 1500, 1600, 1700, 1800, 1900, 2000, 2100, 2200, 2300, 2400, 2500, 2600, 2700, 2800, 2900, 3000};

    const double lambda = 10; //  arrival rate fixed
    const double lambdaBurst = 5.0; // same burst mean
    const int runsPerSize = 5; // better to be odd for median

    if (runsPerSize % 2 == 0) 
    {
        cerr << "error. runsPerSize must be odd (for median computation). exiting.\n";
        return 1;
    }

    // // random number generator
    std::random_device rd;
    std::mt19937 rng(rd());

    // csv file for metrics
    ofstream fout("results.csv");
    if (!fout) 
    {
        cerr << "error. failed to open results.csv\n";
        return 1;
    }

    // header
    fout << "numProcesses,avgTurnaround,avgWaiting,avgResponse\n";


    // loop over processCounts
    for (int numProcesses : processCounts) 
    {
        vector<double> runAvgT, runAvgW, runAvgR;

        cout << "Testing numProcesses = " << numProcesses << endl;
        cout.flush();

        std::exponential_distribution<double> arrival_dist(lambda);
        std::exponential_distribution<double> burst_dist(lambdaBurst);
        for (int run = 0; run < runsPerSize; ++run) 
        {
            vector<Process> procs;
            procs.reserve(numProcesses);

            double curArrival = 0.0;

            // generate numProcesses with fixed lambda
            for (int i = 0; i < numProcesses; ++i) 
            {

                double inter = arrival_dist(rng);
                curArrival += inter;

                double burstD = burst_dist(rng);

                int arrivalInt = max(0, (int) round(curArrival));
                int burstInt = max(1, (int) round(burstD));

                Process p;
                p.pid = i + 1;
                p.arrivalTime = arrivalInt;
                p.burstTime = burstInt;
                p.remainingTime = burstInt;
                p.completionTime = -1;
                p.firstStartTime = -1;
                p.turnAroundTime = 0;
                p.waitingTime = 0;
                p.responseTime = 0;

                procs.push_back(p);
            }

            // run the real scheduling
            simulate_preemptive_sjf(procs);

            double aT = 0, aW = 0, aR = 0;
            compute_averages(procs, aT, aW, aR);

            runAvgT.push_back(aT);
            runAvgW.push_back(aW);
            runAvgR.push_back(aR);
        }

        // median function (sort and get the middle value)
        auto median_of = [&](vector<double> v) -> double 
        {
            sort(v.begin(), v.end());
            return v[v.size() / 2];
        };

        double medT = median_of(runAvgT);
        double medW = median_of(runAvgW);
        double medR = median_of(runAvgR);

        
        fout << numProcesses << "," << medT << "," << medW << "," << medR << "\n";


    }

    fout.close();

    cout << "results.csv generated\n";

    return 0;
}