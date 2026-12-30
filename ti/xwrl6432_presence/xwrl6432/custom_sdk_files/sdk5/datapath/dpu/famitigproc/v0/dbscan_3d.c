#include "dbscan_3d.h"
#include <math.h>

void dbscanOutputDataInit_3d(DBscanOutput *dbscanOutputData)
{
    int i;
    for (i=0;i<MAX_POINTS;i++) dbscanOutputData->indices[i] = 0;
    for (i=0;i< MAX_CLUSTERS;i++) 
    {
        dbscanOutputData->numPointsCluster[i] = 0;
        dbscanOutputData->clusterCentroids[i].x = 0;
        dbscanOutputData->clusterCentroids[i].y = 0;
        dbscanOutputData->clusterCentroids[i].z = 0;
        dbscanOutputData->clusterSNR[i] = 0;
        dbscanOutputData->maxSNRinCluster[i]          = 0;
        dbscanOutputData->containsMajorMotionPt[i] = 0;
    }
    dbscanOutputData->numClusters = 0;
}

int findNeighbours_3d(int i, float epsilon, int *neighbours, int numPoints)
{
    int j, numNeighbours = 0;
    for(j=0;j<numPoints;j++)
    {
        if(i != j)
        {
            float distance;
            if(i > j) distance = distances[(i - 1) * i / 2 + j];
            else distance = distances[(j - 1) * j / 2 + i];
            if(distance <= epsilon) neighbours[numNeighbours++] = j;
        }
    }
    neighbours[numNeighbours++] = i;
    return numNeighbours;
}

void expandCluster_3d(int point, int *neighbours, int numNeighbours, int clusterID, float epsilon, int16_t minPoints, int *visited, int numPoints, DBscanOutput *dbscanOutputData, DPIF_PointCloudCartesianExt *points, uint8_t *pointTypeAccum)
{
    dbscanOutputData->indices[point] = clusterID;
    dbscanOutputData->numPointsCluster[clusterID - 1] = 1;
    dbscanOutputData->clusterCentroids[clusterID - 1].x += points[point].x;
    dbscanOutputData->clusterCentroids[clusterID - 1].y += points[point].y;
    dbscanOutputData->clusterCentroids[clusterID - 1].z += points[point].z;
    dbscanOutputData->clusterSNR[clusterID - 1] += points[point].snr;
    dbscanOutputData->maxSNRinCluster[clusterID - 1] = points[point].snr;
    /* To check if atleat 1-major motion point in the cluster*/
    if(pointTypeAccum[point]==0)
    {
        dbscanOutputData->containsMajorMotionPt[clusterID - 1] = 1;
    }
    int k=0;
    while (1)
    {
        int j = neighbours[k];
        if(!visited[j])
        {
            visited[j] = 1;
            int newNeighbours[MAX_POINTS];
            int numNewNeighbours = findNeighbours_3d(j, epsilon, newNeighbours, numPoints);
            if(numNewNeighbours >= minPoints)
            {
                int i=0,j=numNeighbours;
                for(i=0;i<numNewNeighbours;i++)
                {
                    if(newNeighbours[i] == k) continue;
                    int l, flag = 0;
                    for(l=0;l<numNeighbours;l++)
                    {
                        if(newNeighbours[i] == neighbours[l])
                        {
                            flag = 1;
                            break;
                        }
                    }
                    if(!flag) neighbours[j++] = newNeighbours[i];
                }
                numNeighbours = j;
            }
        }
        if(dbscanOutputData->indices[j] == 0) 
        {
            dbscanOutputData->indices[j] = clusterID;
            dbscanOutputData->numPointsCluster[clusterID - 1]++;
            dbscanOutputData->clusterCentroids[clusterID - 1].x += points[j].x;
            dbscanOutputData->clusterCentroids[clusterID - 1].y += points[j].y;
            dbscanOutputData->clusterCentroids[clusterID - 1].z += points[j].z;
            dbscanOutputData->clusterSNR[clusterID - 1] += points[j].snr;
            dbscanOutputData->maxSNRinCluster[clusterID - 1] = MAX(points[j].snr, dbscanOutputData->maxSNRinCluster[clusterID - 1]);
            /* To check if atleat 1-major motion point in the cluster*/
            if(pointTypeAccum[j]==0)
            {
                dbscanOutputData->containsMajorMotionPt[clusterID - 1] = 1;
            }
        }
        k++;
        if(k>=numNeighbours) break;
    }
}

void calculateDistances_3d(DPIF_PointCloudCartesianExt *points, int numPoints)
{
    int i, j;
    for(i=0;i<numPoints;i++)
    {
        for(j=0;j<i;j++)
        {
            distances[(i - 1) * i / 2 + j] = (float)sqrt(pow(points[i].x - points[j].x, 2) + pow(points[i].y - points[j].y, 2) + pow(points[i].z - points[j].z, 2));
        }
    }
}

void dbscan_3d(DPIF_PointCloudCartesianExt *points, int numPoints, float epsilon, int16_t minPoints, DBscanOutput *dbscanOutputData, uint8_t* pointTypeAccum)
{
    int clusterID = 0;
    int visited[MAX_POINTS] = {0};
    int isnoise[MAX_POINTS] = {0};
    int point;
    int i;

    calculateDistances_3d(points, numPoints);

    for(point=0;point<numPoints;point++)
    {
        if(!visited[point])
        {
            visited[point] = 1;
            int neighbours[MAX_POINTS];
            int numNeighbours = findNeighbours_3d(point, epsilon, neighbours, numPoints);

            if(numNeighbours < minPoints) isnoise[point] = 1;
            else expandCluster_3d(point, neighbours, numNeighbours, ++clusterID, epsilon, minPoints, visited, numPoints, dbscanOutputData, points, pointTypeAccum);
        }
    }
    dbscanOutputData->numClusters = clusterID;
    for(i=0;i<dbscanOutputData->numClusters;i++)
    {
        dbscanOutputData->clusterCentroids[i].x /= dbscanOutputData->numPointsCluster[i];
        dbscanOutputData->clusterCentroids[i].y /= dbscanOutputData->numPointsCluster[i];
        dbscanOutputData->clusterCentroids[i].z /= dbscanOutputData->numPointsCluster[i];
        dbscanOutputData->clusterSNR[i] /= dbscanOutputData->numPointsCluster[i];
    }
}

