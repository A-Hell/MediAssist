#pragma once   

#include "../Common.h"

class FileManager;
class DepartmentManager;

class Graph
{
private:
    struct Vertex
    {
        int id;
        vector<int> neighbors;
    };

    vector<Vertex> adjacencyList;

    friend class FileManager;
    friend class DepartmentManager;

    int findVertexIndex(int id) const
    {
        for (size_t i = 0; i < adjacencyList.size(); i++)
        {
            if (adjacencyList[i].id == id)
            {
                return static_cast<int>(i);
            }
        }
        return -1;
    }

    bool containsNeighbor(const vector<int>& neighbors, int id) const
    {
        for (size_t i = 0; i < neighbors.size(); i++)
        {
            if (neighbors[i] == id)
            {
                return true;
            }
        }
        return false;
    }

    void dfsHelper(int vertexIndex, vector<bool>& visited, vector<int>& order) const
    {
        visited[vertexIndex] = true;
        order.push_back(adjacencyList[vertexIndex].id);

        const vector<int>& neighbors = adjacencyList[vertexIndex].neighbors;
        for (size_t i = 0; i < neighbors.size(); i++)
        {
            int neighborIndex = findVertexIndex(neighbors[i]);
            if (neighborIndex != -1 && !visited[neighborIndex])
            {
                dfsHelper(neighborIndex, visited, order);
            }
        }
    }

public:
    bool addVertex(int id)
    {
        if (findVertexIndex(id) != -1)
        {
            return false;
        }

        adjacencyList.push_back({ id, {} });
        return true;
    }

    bool removeVertex(int id)
    {
        int index = findVertexIndex(id);
        if (index == -1)
        {
            return false;
        }

        adjacencyList.erase(adjacencyList.begin() + index);

        // Remove all in-edges referencing the deleted vertex
        for (size_t i = 0; i < adjacencyList.size(); i++)
        {
            vector<int>& neighbors = adjacencyList[i].neighbors;
            for (size_t j = 0; j < neighbors.size(); j++)
            {
                if (neighbors[j] == id)
                {
                    neighbors.erase(neighbors.begin() + j);
                    break;
                }
            }
        }

        return true;
    }

    bool addEdge(int source, int destination)
    {
        int sourceIndex = findVertexIndex(source);
        int destinationIndex = findVertexIndex(destination);
        if (sourceIndex == -1 || destinationIndex == -1)
        {
            return false;
        }

        if (containsNeighbor(adjacencyList[sourceIndex].neighbors, destination))
        {
            return false;
        }

        adjacencyList[sourceIndex].neighbors.push_back(destination);
        return true;
    }

    bool removeEdge(int source, int destination)
    {
        int sourceIndex = findVertexIndex(source);
        int destinationIndex = findVertexIndex(destination);
        if (sourceIndex == -1 || destinationIndex == -1)
        {
            return false;
        }

        vector<int>& neighbors = adjacencyList[sourceIndex].neighbors;
        for (size_t i = 0; i < neighbors.size(); i++)
        {
            if (neighbors[i] == destination)
            {
                neighbors.erase(neighbors.begin() + i);
                return true;
            }
        }

        return false;
    }

    vector<int> getNeighbors(int id) const
    {
        int index = findVertexIndex(id);
        if (index == -1)
        {
            return {};
        }

        return adjacencyList[index].neighbors;
    }

    void display() const
    {
        if (adjacencyList.empty())
        {
            cout << "Graph is empty." << endl;
            return;
        }

        for (size_t i = 0; i < adjacencyList.size(); i++)
        {
            cout << adjacencyList[i].id << " -> ";
            const vector<int>& neighbors = adjacencyList[i].neighbors;
            if (neighbors.empty())
            {
                cout << "None";
            }
            else
            {
                for (size_t j = 0; j < neighbors.size(); j++)
                {
                    cout << neighbors[j];
                    if (j + 1 < neighbors.size())
                    {
                        cout << ", ";
                    }
                }
            }
            cout << endl;
        }
    }

    vector<int> BFS(int start) const
    {
        vector<int> order;
        int startIndex = findVertexIndex(start);
        if (startIndex == -1)
        {
            return order;
        }

        vector<bool> visited(adjacencyList.size(), false);
        vector<int> queue;
        size_t front = 0;

        visited[startIndex] = true;
        queue.push_back(startIndex);

        while (front < queue.size())
        {
            int currentIndex = queue[front++];
            order.push_back(adjacencyList[currentIndex].id);

            const vector<int>& neighbors = adjacencyList[currentIndex].neighbors;
            for (size_t i = 0; i < neighbors.size(); i++)
            {
                int neighborIndex = findVertexIndex(neighbors[i]);
                if (neighborIndex != -1 && !visited[neighborIndex])
                {
                    visited[neighborIndex] = true;
                    queue.push_back(neighborIndex);
                }
            }
        }

        return order;
    }

    vector<int> DFS(int start) const
    {
        vector<int> order;
        int startIndex = findVertexIndex(start);
        if (startIndex == -1)
        {
            return order;
        }

        vector<bool> visited(adjacencyList.size(), false);
        dfsHelper(startIndex, visited, order);
        return order;
    }
};