#ifndef DBSCAN_H_
#define DBSCAN_H_

#include "define.h"
#include "famitig.h"

#define MAX_POINTS 50
#ifdef MAX_CLUSTERS
    #undef MAX_CLUSTERS
#endif
#define MAX_CLUSTERS 10

typedef struct DBscanOutput
{
    int indices[MAX_POINTS];
    int numPointsCluster[MAX_CLUSTERS];
    int numClusters;
    xyz clusterCentroids[MAX_CLUSTERS];
    float clusterSNR[MAX_CLUSTERS];
    float maxSNRinCluster[MAX_CLUSTERS];
    uint8_t containsMajorMotionPt[MAX_CLUSTERS];
} DBscanOutput;


float distances[MAX_POINTS * (MAX_POINTS + 1) / 2];

void dbscanOutputDataInit_3d(DBscanOutput *dbscanOutputData);

void dbscan_3d(DPIF_PointCloudCartesianExt *points, int numPoints, float epsilon, int16_t minPoints, DBscanOutput *dbscanOutputData, uint8_t* pointTypeAccum);

#endif