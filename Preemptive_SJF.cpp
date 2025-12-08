#include <iostream>
#include <vector> 
#include <algorithm>
#include <iomanip> 
#include <fstream> 
#include <random> // for random number generation (for exponential distribution)
#include <cmath> 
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

/*
Generate a random number from an exponential distribution with given rate.

    Used to simulate:
        Arrival times: intervals between process arrivals follow exponential dist.
        Burst times: CPU time required follows exponential distribution

        Exponential distribution models "memoryless" processes (e.g., inter-arrival times
 * in queuing systems). Rate lambda = 1/mean.
*/

double rand_exp(std::mt19937 &rng, double lambda) 
{
    if (lambda <= 0) 
    {
        return 0.0;  // invalid rate returns 0
    }
    std::exponential_distribution<double> dist(lambda);
    return dist(rng);  // generate and return sample
}

/*
runs preemptive SJF scheduling simulations across multiple arrival rates (lambda) with multiple independent runs per rate

    21 arrival rates (lambda) from 0.2 to 3.0 processes/time unit
    5 independent runs per arrival rate
    50 processes per run
    measures Turnaround Time, Waiting Time, Response Time
    outputs 3 CSV files (one per metric) with per-run results + medians
 */
int main() 
{
    // fast I/O optimization for competitive programming (wouldn't work without this)
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    // Parameters of this experiment
    const int numProcesses = 50; // number of processes to generate per run
    const double meanBurst = 8.0; // mean CPU burst time 
    const int runsPerLambda = 5; // number of runs per arrival rate (should be odd to obtain the median easier)
    const int numLambdaPoints = 21; // number of arrival rate points to test
    const double lambdaMin = 0.2; // minimum arrival rate (processes/time unit)
    const double lambdaMax = 3.0; // maximum arrival rate

    // (check) runsPerLambda must be odd to compute median correctly
    if (runsPerLambda % 2 == 0) 
    {
        cerr << "error. runsPerLambda must be odd (for median computation). exiting.\n";
        return 1;
    }

    // create 21 evenly-spaced arrival rates from lambdaMin to lambdaMax
    vector<double> lambdas;
    for (int i = 0; i < numLambdaPoints; ++i) 
    {
        // linear interpolation -> t goes from 0 to 1
        double t = (double)i / (numLambdaPoints - 1);
        double lambda = lambdaMin + t * (lambdaMax - lambdaMin);
        lambdas.push_back(lambda);
    }

    // random number generator
    std::random_device rd; // get random seed (starting point for randomness) from OS
    std::mt19937 rng(rd()); // Mersenne Twister engine (fast and good quality)


    // create three .csv files to store results for each metric
    ofstream foutT("turnaround.csv");
    ofstream foutW("waiting.csv");
    ofstream foutR("response.csv"); 
    
    // check if files opened successfully
    if (!foutT || !foutW || !foutR) 
    {
        cerr << "error. ffailed to open output CSV files.\n";
        return 1;
    }

    // write CSV headers
    // format chosen: lambda,run1,run2,...,run5,median
    foutT << "lambda";
    foutW << "lambda";
    foutR << "lambda";
    for (int r = 1; r <= runsPerLambda; ++r) 
    {
        foutT << ",run" << r;
        foutW << ",run" << r;
        foutR << ",run" << r;
    }
    foutT << ",median\n";
    foutW << ",median\n";
    foutR << ",median\n";


    cout << "Running experiment: " << numLambdaPoints << " lambda points, " << runsPerLambda << " runs per point, " << numProcesses << " procs/run\n";


    // for each arrival rate (lambda)
    for (double lambda : lambdas) 
    {
        // storage for averages from all runs at this lambda
        vector<double> runAvgT, runAvgW, runAvgR; // turnaroundtime, waitingtime, responsetime for each run
        
        cout << "Lambda = " << fixed << setprecision(3) << lambda << " ... ";
        cout.flush(); 

        // run the scheduler multiple times at this arrival rate
        for (int run = 0; run < runsPerLambda; ++run) 
        {
            // Generate numProcesses with exponentially-distributed arrivals and burst times
            vector<Process> procs;
            procs.reserve(numProcesses);
            
            double curArrival = 0.0; // cumulative arrival time
            double rateBurst = 1.0 / meanBurst; // burst time rate = 1/mean
            
            for (int i = 0; i < numProcesses; ++i) 
            {
                // inter-arrival time -> exponential with rate lambda
                double inter = rand_exp(rng, lambda);
                curArrival += inter;  // add to cumulative
                
                // burst time -> exponential with rate 1/meanBurst
                double burstD = rand_exp(rng, rateBurst);
                
                // convert to integer time units (round up and minimum = 1)
                int arrivalInt = max(0, (int)ceil(curArrival));
                int burstInt = max(1, (int)ceil(burstD));
                
                // create process with generated parameters
                Process p;
                p.pid = i + 1;
                p.arrivalTime = arrivalInt;
                p.burstTime = burstInt;
                p.remainingTime = burstInt; // initially = burst time
                p.completionTime = -1;
                p.firstStartTime = -1; // not yet scheduled
                p.turnAroundTime = 0;
                p.waitingTime = 0;
                p.responseTime = 0;
                procs.push_back(p);
            }

            // execute preemptive SJF
            simulate_preemptive_sjf(procs);

            // compute metrics for this run
            double aT = 0, aW = 0, aR = 0; // averages fr this run
            compute_averages(procs, aT, aW, aR);
            
            // store in vectors (to calculate the median of the multiple runs)
            runAvgT.push_back(aT);
            runAvgW.push_back(aW);
            runAvgR.push_back(aR);
        }
        // get the median (lambda is odd so median is the middle element after sorting)
        auto median_of = [&](vector<double> v) -> double 
        {
            sort(v.begin(), v.end()); // sort 
            int m = v.size();
            return v[m / 2]; // middle element
        };

        double medT = median_of(runAvgT); // median Turnaround time
        double medW = median_of(runAvgW); // median Waiting time
        double medR = median_of(runAvgR); // median response time

        // write to .csv files
        // turnaround 
        foutT << lambda;
        for (double v : runAvgT) foutT << "," << v;
        foutT << "," << medT << "\n";

        // waiting 
        foutW << lambda;
        for (double v : runAvgW) foutW << "," << v;
        foutW << "," << medW << "\n";

        // response 
        foutR << lambda;
        for (double v : runAvgR) foutR << "," << v;
        foutR << "," << medR << "\n";


        cout << "done (median tat=" << medT << ", wt=" << medW << ", rt=" << medR << ")\n";
    }  

    foutT.close();
    foutW.close();
    foutR.close();


    cout << "\nexperiment complete \n";
    cout << ".csv files generated:\n";
    cout << "   turnaround.csv\n";
    cout << "   waiting.csv\n";
    cout << "   response.csv \n";

    return 0;  
}
