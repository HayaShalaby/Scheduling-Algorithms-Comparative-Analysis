#include <iostream>
#include <vector>
#include <algorithm>
#include <iomanip>
using namespace std;

struct Process 
{
    int pid;
    double arrival;
    double burst;
    double waiting;
    double turnaround;
    double response;
};
  bool isArrival(const Process &a, const Process &b) 
   {
    return a.arrival < b.arrival;
   }

int main() {
    int number_of_processes;
    cout << "number of processes you want: ";
    cin >> number_of_processes;

    vector<Process> p(number_of_processes);

    for (int i = 0; i < number_of_processes; i++) 
    {
        p[i].pid = i + 1;
        cout << "please write the arrival time of P" << p[i].pid;
        cin >> p[i].arrival;
        cout << "please write the burst time of P" << p[i].pid;
        cin >> p[i].burst;
        cout << endl;
    }

 

    sort(p.begin(), p.end(), isArrival);

    double timeline = 0;
    
    for(int i = 0; i < number_of_processes; i++) 
    {
        if(timeline < p[i].arrival) 
        {
            timeline = p[i].arrival;
        }
        p[i].waiting = timeline - p[i].arrival;
        p[i].response = p[i].waiting;
        timeline = timeline + p[i].burst;
        p[i].turnaround = timeline - p[i].arrival;
    }
    double total_wait = 0;
    double total_turn = 0;
    double total_resp = 0;
    
    for(int i = 0; i < number_of_processes; i++) 
    {
        total_wait += p[i].waiting;
        total_turn += p[i].turnaround;
        total_resp += p[i].response;
    }
    
    double avg_wait = total_wait / number_of_processes;
    double avg_turn = total_turn / number_of_processes;
    double avg_resp = total_resp / number_of_processes;
    
  
cout << "\n\n";
cout << "========================================\n";
cout << "          FCFS SCHEDULING RESULTS       \n";
cout << "========================================\n\n";

cout << "Process Table:\n";
cout << "-------------\n";

for(int i = 0; i < number_of_processes; i++) 
{
    cout << "P" << p[i].pid << ": ";
    cout << "Arrives at " << p[i].arrival << ", ";
    cout << "Burst " << p[i].burst << ", ";
    cout << "Waits " << p[i].waiting << ", ";
    cout << "Turnaround " << p[i].turnaround << ", ";
    cout << "Response " << p[i].response << "\n";
}

cout << "\n";
cout << "----------------------------------------\n";

cout << "\nSummary:\n";
cout << "--------\n";
cout << "Total processes: " << number_of_processes << "\n";
cout << "Average waiting time: " << avg_wait << "\n";
cout << "Average turnaround time: " << avg_turn << "\n";
cout << "Average response time: " << avg_resp << "\n";

cout << "\n";
cout << "========================================\n";
    
    return 0;
}