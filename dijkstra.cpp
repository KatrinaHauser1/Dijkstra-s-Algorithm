#include <iostream>
#include <string>
#include <climits>
#include <fstream>
#include <cstdlib>
#include <vector>
#include <algorithm>
#include <iomanip>
#include "graph.h"
#include "queue.h"
#include "HashTable.h"
#include "LinkedList.h"

using namespace std;

struct Vertex {
	string city;
	bool marked = false;
	int distance = INT_MAX;
	string previous = "-";
};

bool isValidInput(int argc, char** argv);

void readFile(string inputFile, Graph<string> &myGraph, Queue<string> &myQ, int &size);

void Dijkstra(Graph<string> &myGraph, Queue<string> &myQ, int size);

bool hasCycle(Graph<string> &myGraph, Queue<string> &myQ);

bool DFS(Graph<string> &myGraph, string start, vector<string> &visited, vector<string> &path);

void printStart(Queue<string> myQ, int size);

string getStart(Vertex myA[], int size );

int getIndex(string s, Vertex myA[],int size);

void makeArray (Queue<string> myQ, Vertex myA[],int &size);

void printRow(Vertex myA[], int index, int size);

int findMin (Vertex myA[], int size);

bool isValidCity(string s, Vertex myA[], int size);

int main(int argc, char** argv) {

	if (!isValidInput(argc,argv)) {
		cout << "Input is not valid" << endl;
		return 1;
	}

	Graph<string> myGraph(50);
	Queue<string> myQ(50);

	int size = 0;
	readFile(argv[1], myGraph, myQ, size);

	Dijkstra(myGraph,myQ, size);
	
	return 0;
}


// returns a bool if the user input/file is valid (2 arguments and a file that ends in .dat)
bool isValidInput(int argc, char** argv) {
	string fileName = argv[1];
	return (argc == 2 && fileName.length() > 3 && fileName.substr(fileName.length()-4) == ".dat");
}

//takes an inputfile and builds the graph and queue with it
//returns an int keeping track of our # of vertices
//uses a HashTable to check if a city has already been added
void readFile(string inputFile, Graph<string> &myGraph, Queue<string> &myQ, int &size){

	ifstream input(inputFile);
	
	string notfound = "-"; // value we compare to (possible since duplicates will be added)
	HashTable<string> alreadySeen(notfound,101); // 50 is max possible size, so 2n would be 100 but prime numbers are more efficient so 101

	int count = 0; // track size of hashtable

	string line;
	while (getline(input, line)) {

		int loc1 = line.find(';'); // split at ;
		int loc2 = line.find(';', loc1+1);


		string origin = line.substr(0,loc1);
		string destination = line.substr(loc1 + 1, loc2 - loc1 - 1);
		int weight = stoi(line.substr(loc2+1));
		
		if (alreadySeen.find(origin) == notfound) {	
			alreadySeen.insert(origin);
			myGraph.AddVertex(origin);
			myQ.enqueue(origin);	
			count++;
		}

		if (alreadySeen.find(destination) == notfound) {
			alreadySeen.insert(destination);
			myGraph.AddVertex(destination);
			myQ.enqueue(destination);
			count++;
		}

		myGraph.AddEdge(origin, destination, weight); //edges are allways added
	}
	size = count;
}


//runs dijkstras algorithm and prints a summary, and finds cycles
void Dijkstra(Graph<string> &myGraph, Queue<string> &myQ, int size) {
	
	Vertex myA[50];

	printStart(myQ, size); 

	makeArray(myQ, myA, size); //create array with vertices

	string startCity = getStart(myA, size);
	int startIndex = getIndex(startCity, myA, size);

	int progress = 0; // how many have we marked

	myA[startIndex].distance = 0;
	myA[startIndex].previous = "N/A";

	while (progress < size) { // while not all marked, we keep going

	
		Queue<string> possiblePaths(50);
		
		int index = findMin(myA, size);
		if (index == -1) { break; } //no unmarked vertices left;

		printRow(myA, index, size);

		myGraph.GetToVertices(myA[index].city, possiblePaths);

		myA[index].marked = true;
		progress++;

		while (!possiblePaths.isEmpty()) {

			string nextCity = possiblePaths.getFront();
			int nextCityIndex = getIndex(nextCity, myA, size);
			int nextCityWeight = myGraph.WeightIs(myA[index].city, nextCity);

			possiblePaths.dequeue(); // removes top element(nextCity)from possible paths since we checked it
			
			if (myA[index].distance != INT_MAX) { 
				int potentialPath = nextCityWeight + myA[index].distance;

				if (!myA[nextCityIndex].marked && potentialPath < myA[nextCityIndex].distance) { // finding shortest path with prevoius distance
					myA[nextCityIndex].distance = potentialPath;
					myA[nextCityIndex].previous = myA[index].city;
				}
			}
		}
	}

	if (hasCycle(myGraph, myQ)) { 
		cout << "----------------------" << endl;
		cout << "This graph has a cycle" << endl;
	}
}


// function that checks if graph is acyclic
bool hasCycle(Graph<string> &myGraph, Queue<string> &myQ) {
	vector<string> visited; //keeps track of all visited nodes
	
	while(!myQ.isEmpty()) {
		string start = myQ.getFront();
		myQ.dequeue();

		if (find(visited.begin(), visited.end(), start) == visited.end()) {
			vector<string> path;
			if (DFS(myGraph, start, visited, path)){ // call to recursive function
				return true;
			}
		}
	}
	cout << "No cycle detected" << endl;
	return false;
}

//recursive function that checks for cycles within all paths
bool DFS(Graph<string> &myGraph, string start, vector<string> &visited, vector<string> &path) {

	path.push_back(start);

	Queue<string> possiblePaths(50);
	myGraph.GetToVertices(start, possiblePaths); //all possible paths

	while (!possiblePaths.isEmpty()) {
		string next = possiblePaths.getFront();
		possiblePaths.dequeue();

		if (find(path.begin(), path.end(), next) != path.end()) { // if we cant find next in path
			return true;
		}
	
		if(find(visited.begin(), visited.end(), next) == visited.end()) { // if we DO find it in path
			if (DFS(myGraph, next, visited, path)) {; // AND recursive call find the node again
				return true; // found cycle
			}
		}
	}
	visited.push_back(start); // add start to all marked nodes
	path.pop_back(); //remove last value from path 
	return false; // if we have never found a cycle --> no cycle
}


//prints the start of the table including the cosmetic stuff and the sorted list of cities
void printStart(Queue<string> myQ, int size) {

	cout << "---------------- DIJKSTRA'S ALGORITHM-----------------" << endl;

	vector<string> sortedVertices;
	while (!myQ.isEmpty()) {

		sortedVertices.push_back(myQ.getFront());
		myQ.dequeue();
	}
	
	sort(sortedVertices.begin(), sortedVertices.end());

        cout << "A weighted graph has been built for these " << size << " cities: " << endl;
	for (int i = 0; i < size; i++) {
		cout << sortedVertices[i] << "         ";
		if ( (i+1) % 3 == 0){ // new line every 3rd item
			cout << endl;
		}
	}
	cout << endl;
	cout << "------------------------------------------------------" << endl;
}



//gets starting city from input, loop until they enter a valid city or chose to exit
string getStart(Vertex myA[], int size ) {

	string city;
	string startIndex;

	while (true) {
		cout << "Please enter a starting city (type stop to exit)" << endl;
		getline(cin, city);
		if (isValidCity(city, myA, size)) {
			break;
		}
		if (city == "stop") {
			exit(1);
		}
		cout << "The entered city does not exist." << endl;
	}
	cout << "Vertex                 Distance               Previous" << endl;
	return city;
}

//gets index of string in array, -1 if not found
int getIndex(string s, Vertex myA[], int size){

	for (int i = 0;i < size;i++) {
		if (myA[i].city == s) 
			return i; 
	}
	return -1;
}


// iitialises our array with the cities from the queue (not by reference so we dont mess with the original copy)
void makeArray (Queue<string> myQ, Vertex myA[], int &size){
	
	if (!myQ.isEmpty()) {
		for (int i = 0; i < size; i++) {
			myA[i].city = myQ.getFront();
			myQ.dequeue();
		}
	}
}


//prints a single row in the dijkstra table
void printRow (Vertex myA[], int index, int size) {
	cout << left << setw(25) <<  myA[index].city;  
	if (myA[index].distance == INT_MAX) { 
		cout << "Unreachable";
	}
	else {
        	cout <<  myA[index].distance; 
	} 
	cout << right << setw(25) << myA[index].previous << endl;
}


// find the index of the smallest distance
int findMin (Vertex myA[], int size) {

	int minIndex = -1;
	for (int i = 0; i < size; i++) {
		if ((minIndex == -1 || myA[i].distance < myA[minIndex].distance) && !myA[i].marked) //compare distances AND isnt marked, check for -1 so we have a default 
			minIndex = i;
	}
	return minIndex;
}


//checks if the user inputted value is actually in the array of cities
bool isValidCity(string s, Vertex myA[], int size) {

        for (int i = 0; i < size; i++) {
                if (myA[i].city == s)
                        return true;
        }
        return false;
}



