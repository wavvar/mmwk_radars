/*
 * Copyright (C) 2022-24 Texas Instruments Incorporated
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 *   Redistributions of source code must retain the above copyright
 *   notice, this list of conditions and the following disclaimer.
 *
 *   Redistributions in binary form must reproduce the above copyright
 *   notice, this list of conditions and the following disclaimer in the
 *   documentation and/or other materials provided with the
 *   distribution.
 *
 *   Neither the name of Texas Instruments Incorporated nor the names of
 *   its contributors may be used to endorse or promote products derived
 *   from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 * A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 * OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

// #include "famitig.h"
#include <math.h>
#include <string.h>
#include <stdio.h>
#include "dbscan_3d.h"


/* User defined heap memory and handle */
#define FAMIITGPROC_HEAP_MEM_SIZE  (sizeof(famitigProcObj))
static uint8_t gfamitigProcHeapMem[FAMIITGPROC_HEAP_MEM_SIZE] __attribute__((aligned(HeapP_BYTE_ALIGNMENT)));

uint16_t falseAlarms = 0;
uint32_t falseAlarmFrameNo = 1;

// Global collective output across all the tracks
uint8_t flag_human_counter=0, flag_human_counter_confirmed=0, flag_noCordonOff_after_human=0;

/**
 *  @b Description
 *  @n  Function to account for sensor tilt in X-Z plane
 *
 *  \ingroup    DPU_FAMITIGPROC_INTERNAL_FUNCTION
 *
 *
 * @param[in]  azimTiltAngle Angle of azimuthal tilt
 *
 * @param[in]  elevTiltAngle Angle of elevation tilt
 *
 * @param[in]  rotZX Rotation matrix of X-Z
 *
 *
 */
void calcRotMatZX(float azimTiltAngle, float elevTiltAngle, MATRIX3v3 *rotZX)
{
    float cosE, sinE, cosA, sinA;
    cosE = cos(elevTiltAngle * M_PI/180);
    sinE = sin(elevTiltAngle * M_PI/180);
    cosA = cos(azimTiltAngle * M_PI/180);
    sinA = sin(azimTiltAngle * M_PI/180);

    rotZX->e11 = cosA;
    rotZX->e12 = cosE * sinA;
    rotZX->e13 = sinE * sinA;

    rotZX->e21 = -sinA;
    rotZX->e22 = cosE * cosA;
    rotZX->e23 = sinE * cosA;

    rotZX->e31 = 0;
    rotZX->e32 = -sinE;
    rotZX->e33 = cosE;
}
/**
 *  @b Description
 *  @n  Function to convert sensor coordinates to world coordinates
 *
 *  \ingroup    DPU_FAMITIGPROC_INTERNAL_FUNCTION
 *
 *
 * @param[in]  c_in Cartesian position in sensor coordinates 
 * 
 * @param[in]  wt World transformation parameters
 *
 * @param[in]  c_out Cartesian position in world coordinates
 *
 *
 */
void censor2world(Cartesian_position *c_in, WorldTransformParams *wt, Cartesian_position *c_out)
{
    if (wt->isAzimuthTilted)
    {
        calcRotMatZX(wt->azimTilt, wt->elevTilt, &wt->rotZX);
        /* Rotation around X axes then around Z axis */
        c_out->posX =  wt->rotZX.e11 * c_in->posX + wt->rotZX.e12 * c_in->posY + wt->rotZX.e13 * c_in->posZ ;
        c_out->posY =  wt->rotZX.e21 * c_in->posX + wt->rotZX.e22 * c_in->posY + wt->rotZX.e23 * c_in->posZ ;
        c_out->posZ =  wt->rotZX.e31 * c_in->posX + wt->rotZX.e32 * c_in->posY + wt->rotZX.e33 * c_in->posZ ;
    }
    else
    {
        /* Rotation around X axes */
        c_out->posX =  c_in->posX;
        c_out->posY =  c_in->posY*wt->rotX.cosTheta + c_in->posZ*wt->rotX.sinTheta;
        c_out->posZ = -c_in->posY*wt->rotX.sinTheta + c_in->posZ*wt->rotX.cosTheta;
    }
    /* Move along Z axis */
    c_out->posZ += wt->offsetZ;
}
/**
 *  @b Description
 *  @n  Function to calculate distance between two points
 *
 *  \ingroup    DPU_FAMITIGPROC_INTERNAL_FUNCTION
 *
 *
 * @param[in]  pt1 First point 
 * 
 * @param[in]  pt2 Second point
 *
 */
float distanceBwPts(xyz pt1, xyz pt2)
{
    return sqrt(pow(pt2.x-pt1.x,2)+pow(pt2.y-pt1.y,2));
}

float rangeOfPoint(struct DPIF_PointCloudCartesianExt_t pt)
{
    return sqrt(pow(pt.x,2)+pow(pt.y,2));
}

/**
 *  @b Description
 *  @n  Function to find out the next empty index in the history array.
 *      If history array is full, the oldest index is removed
 *
 *  \ingroup    DPU_FAMITIGPROC_INTERNAL_FUNCTION
 *
 *
 * @param[in]  frameHist History array with xyz coordinates across frames
 *
 */
uint8_t nextIndexHistoryArray(xyz *frameHist)
{
    uint8_t i, arrayIdx = 0;
    for(i=1;i<NUM_FRAMES_HISTORY_STORED;++i)
    {
        if(frameHist[i].y==0)
        {
            arrayIdx = i;
            break;
        }
    }
    return arrayIdx;
}
/**
 *  @b Description
 *  @n  Function to remove the expired track clusters
 *
 *  \ingroup    DPU_FAMITIGPROC_INTERNAL_FUNCTION
 *
 *
 * @param[in]  track Pointer to track information
 *
 */
void removeExpiredTrackClusters(famitigProc_track *track)
{
    uint8_t i, j, k, countExpiredClusters = 0;
    for(i=0;i<track->clusterCount;++i)
    {   /*Loop to check if cluster has expired*/
        if(track->expirationCounter[i]==0)
        {   
            countExpiredClusters++;
            for(j=i;j<track->clusterCount-1;++j)
            {
                track->centroid[j] = track->centroid[j+1];
                track->expirationCounter[j] = track->expirationCounter[j+1];
                track->snrCluster[j] = track->snrCluster[j+1];
                track->frameClusterOrig[j] = track->frameClusterOrig[j+1];
                track->flagHuman[j] = track->flagHuman[j+1];
                track->flagHumanCounter[j] = track->flagHumanCounter[j+1];
                
                for(k=0;k<NUM_FRAMES_HISTORY_STORED;++k)
                {
                    track->frameHistory[j*NUM_FRAMES_HISTORY_STORED+k] = track->frameHistory[(j+1)*NUM_FRAMES_HISTORY_STORED+k];
                }
            }
        }
    }
    track->clusterCount = track->clusterCount-countExpiredClusters;
    for(i=track->clusterCount;i<track->clusterCount+countExpiredClusters;++i)
    {   /*Loop to remove the expired clusters*/
        track->frameClusterOrig[i] = 0;
        track->centroid[i].x = 0;
        track->centroid[i].y = 0;
        track->centroid[i].z = 0;
        track->expirationCounter[i] = 0;
        track->snrCluster[i] = 0;
        track->frameClusterOrig[i] = 0;
        track->flagHuman[i] = 0;
        track->flagHumanCounter[i] = 0;
        memset(&track->frameHistory[i*NUM_FRAMES_HISTORY_STORED], 0, sizeof(xyz)*NUM_FRAMES_HISTORY_STORED);
    }
}
/**
 *  @b Description
 *  @n  Function to remove the expired cordoned track clusters
 *
 *  \ingroup    DPU_FAMITIGPROC_INTERNAL_FUNCTION
 *
 *
 * @param[in]  track Pointer to cordoned track information
 *
 */
void removeExpiredTrackCordonedClusters(famitigProc_trackCordoned *trackCordoned)
{
    uint8_t i, j, countExpiredClusters = 0;
    /*Removal of expired clusters from cordoned buffer*/
    uint8_t currentCount = trackCordoned->clusterCount;
    for(i=0;i<currentCount;++i)
    {
        if(trackCordoned->expirationCounter[i]==0)
        {
            countExpiredClusters++;
            currentCount--; // Decrease valid count to avoid shifting in garbage
            for(j=i;j<currentCount;++j)
            {
                trackCordoned->centroid[j] = trackCordoned->centroid[j+1];
                trackCordoned->expirationCounter[j] = trackCordoned->expirationCounter[j+1];
            }
            --i; // Decrement i to re-check the current position with the shifted element
        }
    }

    trackCordoned->clusterCount = currentCount;
    for(i=trackCordoned->clusterCount;i<trackCordoned->clusterCount+countExpiredClusters;++i)
    {
        trackCordoned->centroid[i].x = 0;
        trackCordoned->centroid[i].y = 0;
        trackCordoned->centroid[i].z = 0;
        trackCordoned->expirationCounter[i] = 0;
    }

    countExpiredClusters = 0;
    /*Removal of expired clusters from temporary buffer*/
    uint8_t currentCountTemp = trackCordoned->clusterCountTemp;
    for(i=0;i<currentCountTemp;++i)
    {
        if(trackCordoned->centroidTemp[i].cordonTempHold==0)
        {
            ++countExpiredClusters;
            currentCountTemp--; // Decrease valid count to avoid shifting in garbage
            for(j=i;j<currentCountTemp;++j)
            {
                trackCordoned->centroidTemp[j].centTemp = trackCordoned->centroidTemp[j+1].centTemp;
                trackCordoned->centroidTemp[j].cordonTempHold = trackCordoned->centroidTemp[j+1].cordonTempHold;
                trackCordoned->centroidTemp[j].countTimes = trackCordoned->centroidTemp[j+1].countTimes;
            }
            --i; // Decrement i to re-check the current position with the shifted element
        }
    }
    trackCordoned->clusterCountTemp = currentCountTemp;
    for(i=trackCordoned->clusterCountTemp;i<trackCordoned->clusterCountTemp+countExpiredClusters;++i)
    {
        trackCordoned->centroidTemp[i].cordonTempHold = 0;
        trackCordoned->centroidTemp[i].countTimes = 0;
        trackCordoned->centroidTemp[i].centTemp.x = 0;
        trackCordoned->centroidTemp[i].centTemp.y = 0;
        trackCordoned->centroidTemp[i].centTemp.z = 0;
    }
}
/**
 *  @b Description
 *  @n  Function to find max-min across frame history
 *
 *  \ingroup    DPU_FAMITIGPROC_INTERNAL_FUNCTION
 *
 *
 * @param[in]  ClusterFrameHistor Pointer to frame history of a cluster
 * 
 * @param[in]  index cluster index
 *
 * @param[in]  xySub Subtracted XY values
 * 
 * @param[in]  testT1T2 0: T1, 1: T2
 *
 *
 */
void minMaxSubXY(xyz *ClusterFrameHistor,uint8_t index, float xySub[], uint8_t testT1T2)
{
    float minValY, maxValY, minValX, maxValX;

    uint8_t loopStart, loopEnd, i, numFramesToStore;

    if(testT1T2)
    {
        numFramesToStore = NUMFRAMES_T2;
    }
    else
    {
        numFramesToStore = NUMFRAMES_T1;
    }

    if(index==0)
    {
        loopStart = NUM_FRAMES_HISTORY_STORED-numFramesToStore;
        loopEnd = NUM_FRAMES_HISTORY_STORED;
    }
    else if(index<=numFramesToStore)
    {
        loopStart = 0;
        loopEnd = index;
    }
    else
    {
        loopStart = index-numFramesToStore;
        loopEnd = index;
    }

    minValY = ClusterFrameHistor[loopStart].y;
    maxValY = ClusterFrameHistor[loopStart].y;
    minValX = ClusterFrameHistor[loopStart].x;
    maxValX = ClusterFrameHistor[loopStart].x;

    for(i=loopStart+1;i<loopEnd;++i)
    {
        minValY = fmin(minValY, ClusterFrameHistor[i].y);
        maxValY = fmax(maxValY, ClusterFrameHistor[i].y);
        minValX = fmin(minValX, ClusterFrameHistor[i].x);
        maxValX = fmax(maxValX, ClusterFrameHistor[i].x);
    }
    
    xySub[0] = fabs(maxValX-minValX);
    xySub[1] = fabs(maxValY-minValY);
}

uint8_t numMajPoints_perFrame[NUM_FRAMES_ACCUMULATED];//number of major motion points
uint8_t numMinPoints_perFrame[NUM_FRAMES_ACCUMULATED];// number of minor motion points
WorldTransformParams worldTransformParams;//world transformation parameters
/**
 *  @b Description
 *  @n  Function to accumulate points across frames for major and minor motion
 *
 *  \ingroup    DPU_FAMITIGPROC_INTERNAL_FUNCTION
 *
 *
 * @param[in]  FamitigProcObj Pointer to famitigProcObj
 * 
 * @param[in]  cfarDetObjOut Pointer to struct where major and minor motion points get stored after poincloud processing
 *
 *
 */
void pointCloudAccumulation(famitigProcObj *FamitigProcObj, DPIF_PointCloudCartesianExt *cfarDetObjOut)
{
    uint8_t i, k, j;//, temp;
    DPIF_PointCloudCartesianExt pointsMajor[MAX_POINTS];
    DPIF_PointCloudCartesianExt pointsMinor[MAX_POINTS];
    uint16_t numPointsMajor;
    uint16_t numPointsMinor;

    FamitigProcObj->res.detObjMinor = &cfarDetObjOut[FamitigProcObj->res.numDetMajor[0]];// Minor motion points after major motion points

    if(FamitigProcObj->res.numDetMajor[0]>NUMPTS_MAJOR_MOTION) // Hard cut off for number of major motion points
        FamitigProcObj->res.numDetMajor[0] = NUMPTS_MAJOR_MOTION;

    if(FamitigProcObj->res.numDetMinor[0]>NUMPTS_MINOR_MOTION)// Hard cut off for number of minor motion points
        FamitigProcObj->res.numDetMinor[0] = NUMPTS_MINOR_MOTION;

    /* Transformation of points to world coordinates */
    if(FamitigProcObj->staticCfg.sceneParams.z!=0 || FamitigProcObj->staticCfg.sceneParams.x!=0 || FamitigProcObj->staticCfg.sceneParams.y!=0 || FamitigProcObj->staticCfg.sceneParams.azimTilt!=0 || FamitigProcObj->staticCfg.sceneParams.elevTilt!=0)
    {   
        if(FamitigProcObj->res.numDetMajor[0]>0 || FamitigProcObj->res.numDetMinor[0]>0)
        {
            numPointsMajor = *(FamitigProcObj->res.numDetMajor);
            if (numPointsMajor > MAX_POINTS)
            {
                numPointsMajor = MAX_POINTS;
            }
            memcpy((void*)(pointsMajor), (void *)(FamitigProcObj->res.detObjMajor), sizeof(DPIF_PointCloudCartesianExt) * numPointsMajor);
            numPointsMinor = *(FamitigProcObj->res.numDetMinor);
            if (numPointsMinor > MAX_POINTS)
            {
                numPointsMinor = MAX_POINTS;
            }
            memcpy((void*)(pointsMinor), (void *)(FamitigProcObj->res.detObjMinor), sizeof(DPIF_PointCloudCartesianExt) * numPointsMinor);
            //Set transformation parameters
            memset((void *)&worldTransformParams, 0, sizeof(WorldTransformParams));
            worldTransformParams.offsetZ = FamitigProcObj->staticCfg.sceneParams.z;
            worldTransformParams.rotX.cosTheta = cos(FamitigProcObj->staticCfg.sceneParams.elevTilt * M_PI / 180);
            worldTransformParams.rotX.sinTheta = sin(FamitigProcObj->staticCfg.sceneParams.elevTilt * M_PI / 180);
            worldTransformParams.azimTilt = FamitigProcObj->staticCfg.sceneParams.azimTilt;
            worldTransformParams.elevTilt = FamitigProcObj->staticCfg.sceneParams.elevTilt;
            if(FamitigProcObj->staticCfg.sceneParams.azimTilt!=0)
            {
                worldTransformParams.isAzimuthTilted = 1;
            } 

            //Transform all points in major motion to world domain
            for(i=0;i<FamitigProcObj->res.numDetMajor[0];i++)
            {
                Cartesian_position c_in, c_out;
                c_in.posX = pointsMajor[i].x;
                c_in.posY = pointsMajor[i].y;
                c_in.posZ = pointsMajor[i].z;

                censor2world(&c_in, &worldTransformParams, &c_out);
                pointsMajor[i].x = c_out.posX + FamitigProcObj->staticCfg.sceneParams.x;
                pointsMajor[i].y = c_out.posY + FamitigProcObj->staticCfg.sceneParams.y;
//                pointsMajor[i].z = c_out.posZ + FamitigProcObj->staticCfg.sceneParams.z;
                pointsMajor[i].z = c_out.posZ;
            }

            //Transform all points in minor motion to world domain
            for(i=0;i<numPointsMinor;i++)
            {
                Cartesian_position c_in, c_out;
                c_in.posX = pointsMinor[i].x;
                c_in.posY = pointsMinor[i].y;
                c_in.posZ = pointsMinor[i].z;

                censor2world(&c_in, &worldTransformParams, &c_out);
                pointsMinor[i].x = c_out.posX + FamitigProcObj->staticCfg.sceneParams.x;
                pointsMinor[i].y = c_out.posY + FamitigProcObj->staticCfg.sceneParams.y;
//                pointsMinor[i].z = c_out.posZ + FamitigProcObj->staticCfg.sceneParams.z;
                pointsMinor[i].z = c_out.posZ;
            }
        }
    }
    /* Accumulate major motion points to a 2D array*/
    numMajPoints_perFrame[FamitigProcObj->staticCfg.globalVars.frameCnt%NUM_FRAMES_ACCUMULATED] = FamitigProcObj->res.numDetMajor[0];
    k=0;
    for(i=0;i<FamitigProcObj->res.numDetMajor[0];++i)
    {
        FamitigProcObj->res.majorMotFrameAccum[(FamitigProcObj->staticCfg.globalVars.frameCnt%NUM_FRAMES_ACCUMULATED)*NUMPTS_MAJOR_MOTION+k]=pointsMajor[i];
        k++;
    }
    /* Accumulate minor motion points to a 2D array*/
    numMinPoints_perFrame[FamitigProcObj->staticCfg.globalVars.frameCnt%NUM_FRAMES_ACCUMULATED] = FamitigProcObj->res.numDetMinor[0];
    k=0;
    for(i=0;i<FamitigProcObj->res.numDetMinor[0];++i)
    {
        FamitigProcObj->res.minorMotFrameAccum[(FamitigProcObj->staticCfg.globalVars.frameCnt%NUM_FRAMES_ACCUMULATED)*NUMPTS_MINOR_MOTION+k]=pointsMinor[i];
        k++;
    }
    /* Check to start if at least one major motion point is present for false alarm detection*/
    if(FamitigProcObj->res.numDetMajor[0]>0)
    {
        FamitigProcObj->staticCfg.globalVars.resetCount = 0;
        FamitigProcObj->staticCfg.globalVars.flagMajorDetected = 1;
    }
    else if(FamitigProcObj->staticCfg.globalVars.flagMajorDetected==1)
    {
        FamitigProcObj->staticCfg.globalVars.resetCount = FamitigProcObj->staticCfg.globalVars.resetCount+1;
        if(FamitigProcObj->staticCfg.globalVars.resetCount>5)
        {
            FamitigProcObj->staticCfg.globalVars.flagMajorDetected=0;
        }
    }
    /* Accumulate the major and minor motion points and its type to a 1D array*/
    k=0;
    if(FamitigProcObj->staticCfg.globalVars.flagMajorDetected==1 && FamitigProcObj->staticCfg.globalVars.frameCnt>=(NUM_FRAMES_ACCUMULATED-1))
    {
        for(i=0;i<NUM_FRAMES_ACCUMULATED;++i)
        {
            for(j=0;j<numMajPoints_perFrame[i];++j)
            {
                FamitigProcObj->staticCfg.globalVars.pointsAccum[k] = FamitigProcObj->res.majorMotFrameAccum[i*NUMPTS_MAJOR_MOTION+j];
                FamitigProcObj->staticCfg.globalVars.pointAccumType[k] = 0;
                k++;
            }
        }
        for(i=0;i<NUM_FRAMES_ACCUMULATED;++i)
        {
            for(j=0;j<numMinPoints_perFrame[i];++j)
            {
                FamitigProcObj->staticCfg.globalVars.pointsAccum[k] = FamitigProcObj->res.minorMotFrameAccum[i*NUMPTS_MINOR_MOTION+j];
                FamitigProcObj->staticCfg.globalVars.pointAccumType[k] = 1;
                k++;
            }
        }
        FamitigProcObj->staticCfg.globalVars.countMajorFrames = FamitigProcObj->staticCfg.globalVars.countMajorFrames+1;
        FamitigProcObj->staticCfg.globalVars.numpointsAccum = k;
    }     
}
/**
 *  @b Description
 *  @n  Function to do clustering and association of points for tracking
 *
 *  \ingroup    DPU_FAMITIGPROC_INTERNAL_FUNCTION
 *
 *
 * @param[in]  FamitigProcObj Pointer to famitigProcObj
 *
 */
void clusteringAndAssociation(famitigProcObj *FamitigProcObj)
{   
    /*Local variables used in this function*/
    /*Ldmin-refers to least distance minimum, Bw - Between distance, Gdmax - Greatest distance max*/
    DPIF_PointCloudCartesianExt pointsLdmin[NUMPTS_MAJOR_MOTION*2];
    DPIF_PointCloudCartesianExt pointsBw[NUMPTS_MAJOR_MOTION*2];
    DPIF_PointCloudCartesianExt pointsGdmax[NUMPTS_MAJOR_MOTION*2];
    uint8_t pointTypeLdmin[NUMPTS_MAJOR_MOTION*2];
    uint8_t pointTypeBw[NUMPTS_MAJOR_MOTION*2];
    uint8_t pointTypeGdmax[NUMPTS_MAJOR_MOTION*2];
    uint8_t numPtsLdmin = 0, numPtsBw = 0, numPtsGdmax = 0;

    uint8_t i, k, j;

    DBscanOutput dbscanOutputDataLdmin, dbscanOutputDataBw, dbscanOutputDataGdmax;

    xyz clusterCentroids[NUM_CLUSTERS];// To hold cluster centroids
    uint8_t majorMotionPt[NUM_CLUSTERS] = {[0 ... NUM_CLUSTERS-1]=0}, numClustersTotal=0, clusterCount = 0;
    float snrCluster[NUM_CLUSTERS]={[0 ... NUM_CLUSTERS-1]=0.0};
    uint8_t flagEntered[NUM_CLUSTERS] = {[0 ... NUM_CLUSTERS-1]=0};
    uint8_t flag_enter, nextIdx;
    float thre;
    /*Start the post-processing only after accumulation of major motion points and fater certain number of frames*/
    if(FamitigProcObj->staticCfg.globalVars.flagMajorDetected==1 && FamitigProcObj->staticCfg.globalVars.frameCnt>=(NUM_FRAMES_ACCUMULATED-1))
    {   
        /*Split the points accumulated to 3-diffn zones for dBScan*/
        for(i=0; i<FamitigProcObj->staticCfg.globalVars.numpointsAccum;++i)
        {
#ifndef SEPERATE_CLUSTERS_BY_RANGE
            if(FamitigProcObj->staticCfg.globalVars.pointsAccum[i].y<FamitigProcObj->staticCfg.tunableParams.Dist_dBScan_cluster_distmin)
#else
            if(rangeOfPoint(FamitigProcObj->staticCfg.globalVars.pointsAccum[i])<FamitigProcObj->staticCfg.tunableParams.Dist_dBScan_cluster_distmin)
#endif
            {   
                if(numPtsLdmin<=NUMPTS_MAJOR_MOTION*2)
                {
                    pointsLdmin[numPtsLdmin] = FamitigProcObj->staticCfg.globalVars.pointsAccum[i];
                    pointTypeLdmin[numPtsLdmin] = FamitigProcObj->staticCfg.globalVars.pointAccumType[i];
                    ++numPtsLdmin;
                }
            }
#ifndef SEPERATE_CLUSTERS_BY_RANGE
            else if(FamitigProcObj->staticCfg.globalVars.pointsAccum[i].y>=FamitigProcObj->staticCfg.tunableParams.Dist_dBScan_cluster_distmin && FamitigProcObj->staticCfg.globalVars.pointsAccum[i].y<=FamitigProcObj->staticCfg.tunableParams.Dist_dBScan_cluster_distmax)
#else
            else if(rangeOfPoint(FamitigProcObj->staticCfg.globalVars.pointsAccum[i])>=FamitigProcObj->staticCfg.tunableParams.Dist_dBScan_cluster_distmin && rangeOfPoint(FamitigProcObj->staticCfg.globalVars.pointsAccum[i])<=FamitigProcObj->staticCfg.tunableParams.Dist_dBScan_cluster_distmax)
#endif
            {   
                if(numPtsBw<=NUMPTS_MAJOR_MOTION*2)
                {
                    pointsBw[numPtsBw] = FamitigProcObj->staticCfg.globalVars.pointsAccum[i];
                    pointTypeBw[numPtsBw] = FamitigProcObj->staticCfg.globalVars.pointAccumType[i];
                    ++numPtsBw;
                }
            }
#ifndef SEPERATE_CLUSTERS_BY_RANGE
            else if(FamitigProcObj->staticCfg.globalVars.pointsAccum[i].y>FamitigProcObj->staticCfg.tunableParams.Dist_dBScan_cluster_distmax)
#else
            else if(rangeOfPoint(FamitigProcObj->staticCfg.globalVars.pointsAccum[i])>FamitigProcObj->staticCfg.tunableParams.Dist_dBScan_cluster_distmax)
#endif
            {
                if(numPtsGdmax<=NUMPTS_MAJOR_MOTION*2)
                {
                    pointsGdmax[numPtsGdmax] = FamitigProcObj->staticCfg.globalVars.pointsAccum[i];
                    pointTypeGdmax[numPtsGdmax] = FamitigProcObj->staticCfg.globalVars.pointAccumType[i];
                    ++numPtsGdmax;
                }
            }
        }
        /* Initiliaze dBScan output params*/
        dbscanOutputDataInit_3d(&dbscanOutputDataLdmin);
        dbscanOutputDataInit_3d(&dbscanOutputDataBw);
        dbscanOutputDataInit_3d(&dbscanOutputDataGdmax);
        //Run DBSCAN for 3 levels of zones
        if(numPtsLdmin>=FamitigProcObj->staticCfg.dbScanParams.ptsMin)
        {    
            dbscan_3d(pointsLdmin, numPtsLdmin, FamitigProcObj->staticCfg.dbScanParams.distMin, FamitigProcObj->staticCfg.dbScanParams.ptsMin, &dbscanOutputDataLdmin, pointTypeLdmin);
        }
        if(numPtsBw>=FamitigProcObj->staticCfg.dbScanParams.ptsBw)
        {    
            dbscan_3d(pointsBw, numPtsBw, FamitigProcObj->staticCfg.dbScanParams.distBw, FamitigProcObj->staticCfg.dbScanParams.ptsBw, &dbscanOutputDataBw, pointTypeBw);
        }
        if(numPtsGdmax>=FamitigProcObj->staticCfg.dbScanParams.ptsMax)
        {    
            dbscan_3d(pointsGdmax, numPtsGdmax, FamitigProcObj->staticCfg.dbScanParams.distMax, FamitigProcObj->staticCfg.dbScanParams.ptsMax, &dbscanOutputDataGdmax, pointTypeGdmax);
        }

        /*Accumulate the clusters across 3-dBScan layers */
        j = 0;
        if(dbscanOutputDataLdmin.numClusters>0)
        {
            for(i=0;i<dbscanOutputDataLdmin.numClusters;++i)
            {
                if(j<NUM_CLUSTERS)
                {
                    clusterCentroids[j] = dbscanOutputDataLdmin.clusterCentroids[i];
                    snrCluster[j] = dbscanOutputDataLdmin.clusterSNR[i];
                    majorMotionPt[j++] = dbscanOutputDataLdmin.containsMajorMotionPt[i];
                    ++numClustersTotal;
                }
            }
        }
        if(dbscanOutputDataBw.numClusters>0)
        {
            for(i=0;i<dbscanOutputDataBw.numClusters;++i)
            {
                if(j<NUM_CLUSTERS)
                {
                    clusterCentroids[j] = dbscanOutputDataBw.clusterCentroids[i];
                    snrCluster[j] = dbscanOutputDataBw.clusterSNR[i];
                    majorMotionPt[j++] = dbscanOutputDataBw.containsMajorMotionPt[i];
                    ++numClustersTotal;
                }
            }
        }
        if(dbscanOutputDataGdmax.numClusters>0)
        {
            for(i=0;i<dbscanOutputDataGdmax.numClusters;++i)
            {
                if(j<NUM_CLUSTERS)
                {
                    clusterCentroids[j] = dbscanOutputDataGdmax.clusterCentroids[i];
                    snrCluster[j] = dbscanOutputDataGdmax.clusterSNR[i];
                    majorMotionPt[j++] = dbscanOutputDataGdmax.containsMajorMotionPt[i];
                    ++numClustersTotal;
                }
            }
        }


        /* Cluster creation or addition of cluster centroids */
        clusterCount = FamitigProcObj->staticCfg.track.clusterCount;
        if(numClustersTotal>0)
        {
            /* Initial cluster addition (from empty scene or start of demo)*/
            if(clusterCount==0)
            {
                for(i=0;i<numClustersTotal;++i)
                {
                    if(clusterCentroids[i].y>0.5 && majorMotionPt[i]==1)
                    {
                        FamitigProcObj->staticCfg.track.centroid[clusterCount] = clusterCentroids[i];
                        FamitigProcObj->staticCfg.track.flagHuman[clusterCount] = 0;
                        FamitigProcObj->staticCfg.track.flagHumanCounter[clusterCount] = 0;
                        memset(&FamitigProcObj->staticCfg.track.frameHistory[clusterCount*NUM_FRAMES_HISTORY_STORED],
                               0, NUM_FRAMES_HISTORY_STORED*sizeof(xyz));
                        FamitigProcObj->staticCfg.track.frameHistory[clusterCount*NUM_FRAMES_HISTORY_STORED] = clusterCentroids[i];
                        FamitigProcObj->staticCfg.track.expirationCounter[clusterCount] = NUMFRAMES_T1;
                        FamitigProcObj->staticCfg.track.snrCluster[clusterCount] = snrCluster[i];
                        flagEntered[clusterCount] = 1;
                        FamitigProcObj->staticCfg.track.frameClusterOrig[clusterCount++] = FamitigProcObj->staticCfg.globalVars.frameCnt;
                        ++FamitigProcObj->staticCfg.track.clusterCount;
                    }
                }
            }
            else
            {
                /* Cluster association if within a certain distance threshold*/
                for(i=0;i<numClustersTotal;++i)
                {
                    flag_enter = 0;
                    if(clusterCentroids[i].y>7)
                        thre = 0.95;
                    else
                        thre = 0.55;
                    
                    if(clusterCentroids[i].y>0.5 && majorMotionPt[i]==1)
                    {
                        for(j=0;j<FamitigProcObj->staticCfg.track.clusterCount;++j)
                        {
                            if(distanceBwPts(clusterCentroids[i], FamitigProcObj->staticCfg.track.centroid[j])<thre)
                            {   /* Associated the formed cluster to a track*/
                                FamitigProcObj->staticCfg.track.centroid[j] = clusterCentroids[i];
                                FamitigProcObj->staticCfg.track.expirationCounter[j] = NUMFRAMES_T1;
                                FamitigProcObj->staticCfg.track.snrCluster[j] = snrCluster[i];
                                flagEntered[j] = 1;
                                flag_enter = 1;
                                nextIdx = nextIndexHistoryArray(&FamitigProcObj->staticCfg.track.frameHistory[j*NUM_FRAMES_HISTORY_STORED]);
                                if(nextIdx!=0)
                                {
                                    FamitigProcObj->staticCfg.track.frameHistory[j*NUM_FRAMES_HISTORY_STORED+nextIdx] = clusterCentroids[i];
                                }
                                else
                                {   /* Shift the history buffer if its full*/
                                    for(k=0;k<NUM_FRAMES_HISTORY_STORED-1;++k)
                                    {
                                        FamitigProcObj->staticCfg.track.frameHistory[j*NUM_FRAMES_HISTORY_STORED+k] = FamitigProcObj->staticCfg.track.frameHistory[j*NUM_FRAMES_HISTORY_STORED+k+1];
                                    }
                                    FamitigProcObj->staticCfg.track.frameHistory[j*NUM_FRAMES_HISTORY_STORED+NUM_FRAMES_HISTORY_STORED-1] = clusterCentroids[i];
                                }
                                break;
                            }
                        }

                
                        if(flag_enter==0)
                        {   /* formation of new cluster if association not possible */
                            if(FamitigProcObj->staticCfg.track.clusterCount<NUM_CLUSTERS)
                            {
                                FamitigProcObj->staticCfg.track.centroid[clusterCount] = clusterCentroids[i];
                                FamitigProcObj->staticCfg.track.flagHuman[clusterCount] = 0;
                                FamitigProcObj->staticCfg.track.flagHumanCounter[clusterCount] = 0;
                                memset(&FamitigProcObj->staticCfg.track.frameHistory[clusterCount*NUM_FRAMES_HISTORY_STORED],
                                       0, NUM_FRAMES_HISTORY_STORED*sizeof(xyz));
                                FamitigProcObj->staticCfg.track.frameHistory[clusterCount*NUM_FRAMES_HISTORY_STORED] = clusterCentroids[i];
                                FamitigProcObj->staticCfg.track.expirationCounter[clusterCount] = NUMFRAMES_T1;
                                FamitigProcObj->staticCfg.track.snrCluster[clusterCount] = snrCluster[i];
                                flagEntered[clusterCount] = 1;
                                FamitigProcObj->staticCfg.track.frameClusterOrig[clusterCount++] = FamitigProcObj->staticCfg.globalVars.frameCnt;
                                ++FamitigProcObj->staticCfg.track.clusterCount;
                            }
                            else
                            { /* Removal of oldest cluster if cluster buffer has overflown*/
                                uint8_t minIdx = 0, minVal = NUMFRAMES_T1;
                                for(k=0;k<NUM_CLUSTERS;++k)
                                {
                                    if(FamitigProcObj->staticCfg.track.expirationCounter[k]<minVal)
                                    {
                                        minIdx = k;
                                        minVal = FamitigProcObj->staticCfg.track.expirationCounter[k];
                                    }
                                }

                                // Remove the cluster by shifting
                                for(j=minIdx;j<NUM_CLUSTERS-1;++j)
                                {
                                    FamitigProcObj->staticCfg.track.frameClusterOrig[j] = FamitigProcObj->staticCfg.track.frameClusterOrig[j+1];
                                    FamitigProcObj->staticCfg.track.centroid[j] = FamitigProcObj->staticCfg.track.centroid[j+1];
                                    FamitigProcObj->staticCfg.track.expirationCounter[j] = FamitigProcObj->staticCfg.track.expirationCounter[j+1];
                                    FamitigProcObj->staticCfg.track.snrCluster[j] = FamitigProcObj->staticCfg.track.snrCluster[j+1];
                                    FamitigProcObj->staticCfg.track.flagHuman[j] = FamitigProcObj->staticCfg.track.flagHuman[j+1];
                                    FamitigProcObj->staticCfg.track.flagHumanCounter[j] = FamitigProcObj->staticCfg.track.flagHumanCounter[j+1];
                                    flagEntered[j] = flagEntered[j+1];
                                    for(k=0;k<NUM_FRAMES_HISTORY_STORED;++k)
                                    {
                                        FamitigProcObj->staticCfg.track.frameHistory[j*NUM_FRAMES_HISTORY_STORED+k] =
                                            FamitigProcObj->staticCfg.track.frameHistory[(j+1)*NUM_FRAMES_HISTORY_STORED+k];
                                    }
                                }

                                // Decrement cluster count since we removed one
                                --FamitigProcObj->staticCfg.track.clusterCount;

                                // Add new cluster at the last position (now available)
                                uint8_t newIdx = NUM_CLUSTERS-1;
                                FamitigProcObj->staticCfg.track.centroid[newIdx] = clusterCentroids[i];
                                FamitigProcObj->staticCfg.track.flagHuman[newIdx] = 0;
                                FamitigProcObj->staticCfg.track.flagHumanCounter[newIdx] = 0;
                                memset(&FamitigProcObj->staticCfg.track.frameHistory[newIdx*NUM_FRAMES_HISTORY_STORED],
                                       0, NUM_FRAMES_HISTORY_STORED*sizeof(xyz));
                                FamitigProcObj->staticCfg.track.frameHistory[newIdx*NUM_FRAMES_HISTORY_STORED] = clusterCentroids[i];
                                FamitigProcObj->staticCfg.track.expirationCounter[newIdx] = NUMFRAMES_T1;
                                FamitigProcObj->staticCfg.track.snrCluster[newIdx] = snrCluster[i];
                                flagEntered[newIdx] = 1;
                                FamitigProcObj->staticCfg.track.frameClusterOrig[newIdx] = FamitigProcObj->staticCfg.globalVars.frameCnt;

                                // Increment count back since we added one
                                ++FamitigProcObj->staticCfg.track.clusterCount;
                            }
                        }
                    }
                }
            }
        }
    }
    /* Track holding logic which dies down as that cluster is not associated in the forth-coming frames*/
    for(i=0;i<FamitigProcObj->staticCfg.track.clusterCount;++i)
    {
        if(flagEntered[i]==0)
            FamitigProcObj->staticCfg.track.expirationCounter[i] = FamitigProcObj->staticCfg.track.expirationCounter[i]-1;
    }
    removeExpiredTrackClusters(&FamitigProcObj->staticCfg.track);/* Remove the clusters which have expired*/
}
/**
 *  @b Description
 *  @n  Function to check if logic test-T1 has passed (check if movement in X, Y direction is greater than threshold)
 *
 *  \ingroup    DPU_FAMITIGPROC_INTERNAL_FUNCTION
 *
 *
 * @param[in]  FamitigProcObj Pointer to famitigProcObj
 * 
 * @param[in]  index Index where next value can go in array
 * 
 * @param[in]  clusterNo Cluster number
 *
 */
uint8_t LogicT1(famitigProcObj *FamitigProcObj, uint8_t index, uint8_t clusterNo, uint8_t flag_enter_cordoned[])
{   
    uint8_t flag_human = 0, i;
    float diffVal[2]={0.0,0.0};
    //Optimization possible here
    if(FamitigProcObj->staticCfg.trackCordoned.clusterCount==0)
    {
        minMaxSubXY(&FamitigProcObj->staticCfg.track.frameHistory[clusterNo*NUM_FRAMES_HISTORY_STORED], index, diffVal,0);
        if(diffVal[0]>FamitigProcObj->staticCfg.tunableParams.t1Threshold||diffVal[1]>FamitigProcObj->staticCfg.tunableParams.t1Threshold)
        {
            flag_human = 1;
        }
    }
    else
    {
        for(i=0;i<FamitigProcObj->staticCfg.trackCordoned.clusterCount;++i)
        {
            if(distanceBwPts(FamitigProcObj->staticCfg.track.centroid[clusterNo],FamitigProcObj->staticCfg.trackCordoned.centroid[i])<FamitigProcObj->staticCfg.tunableParams.cordonAreadist)
                flag_enter_cordoned[0] = 1;
        }
        if(flag_enter_cordoned[0]==1)
        {
            minMaxSubXY(&FamitigProcObj->staticCfg.track.frameHistory[clusterNo*NUM_FRAMES_HISTORY_STORED], index, diffVal,0);
            if(diffVal[0]>FamitigProcObj->staticCfg.tunableParams.tcordonThreshold||diffVal[1]>FamitigProcObj->staticCfg.tunableParams.tcordonThreshold)
            {
                flag_human = 1;
            }
        }
        else
        {
            minMaxSubXY(&FamitigProcObj->staticCfg.track.frameHistory[clusterNo*NUM_FRAMES_HISTORY_STORED], index, diffVal,0);
            if(diffVal[0]>FamitigProcObj->staticCfg.tunableParams.t1Threshold||diffVal[1]>FamitigProcObj->staticCfg.tunableParams.t1Threshold)
            {
                flag_human = 1;
            }
        }
    }

    return flag_human;   
}
/**
 *  @b Description
 *  @n  Function to check for decision logic test T1/T2 has passed
 *
 *  \ingroup    DPU_FAMITIGPROC_INTERNAL_FUNCTION
 *
 *
 * @param[in]  FamitigProcObj Pointer to famitigProcObj
 *
 */
void decisionLogic(famitigProcObj *FamitigProcObj)
{
    uint8_t i, nextIndex, flag_human=0, flag_enter_cordoned[1]={0};
    float diffVal[2] = {0.0, 0.0};// For T2 test

    if(FamitigProcObj->staticCfg.track.clusterCount>0)
    {
        /*Test for T1 logic*/
        for(i=0;i<FamitigProcObj->staticCfg.track.clusterCount;++i)
        {
            nextIndex = nextIndexHistoryArray(&FamitigProcObj->staticCfg.track.frameHistory[i*NUM_FRAMES_HISTORY_STORED]);
            flag_human = LogicT1(FamitigProcObj, nextIndex, i, flag_enter_cordoned);

            if(FamitigProcObj->staticCfg.track.flagHuman[i]==0 && FamitigProcObj->staticCfg.track.flagHuman[i]!=2 && flag_human)
            {
                FamitigProcObj->staticCfg.track.flagHuman[i]=1;
                FamitigProcObj->staticCfg.track.flagHumanCounter[i] = NUMFRAMES_T1;
            }
        }
        /*Test for T2 logic*/
        for(i=0;i<FamitigProcObj->staticCfg.track.clusterCount;++i)
        {
            nextIndex = nextIndexHistoryArray(&FamitigProcObj->staticCfg.track.frameHistory[i*NUM_FRAMES_HISTORY_STORED]);
            minMaxSubXY(&FamitigProcObj->staticCfg.track.frameHistory[i*NUM_FRAMES_HISTORY_STORED], nextIndex, diffVal,1);
            if(flag_enter_cordoned[0]==1)
            {
                if(diffVal[0]>FamitigProcObj->staticCfg.tunableParams.tcordonThreshold||diffVal[1]>FamitigProcObj->staticCfg.tunableParams.tcordonThreshold)
                {
                    FamitigProcObj->staticCfg.track.flagHuman[i]=2;
                    FamitigProcObj->staticCfg.track.flagHumanCounter[i] = NUMFRAMES_T1*5;// Hold on for more time when T2 test is passed
                }
            }
            else
            {
                if(diffVal[0]>FamitigProcObj->staticCfg.tunableParams.t2Threshold||diffVal[1]>FamitigProcObj->staticCfg.tunableParams.t2Threshold)
                {
                    FamitigProcObj->staticCfg.track.flagHuman[i]=2;
                    FamitigProcObj->staticCfg.track.flagHumanCounter[i] = NUMFRAMES_T1*5;// Hold on for more time when T2 test is passed
                }
            }
        }
    }
}
/**
 *  @b Description
 *  @n  Function to cordon off zones if test T2 has not passed
 *
 *  \ingroup    DPU_FAMITIGPROC_INTERNAL_FUNCTION
 *
 *
 * @param[in]  FamitigProcObj Pointer to famitigProcObj
 *
 */
void cordonOffZones(famitigProcObj *FamitigProcObj)
{
    uint8_t i, j, zeroPos, flag_add_cordon, flag_add, clusterCountTemp;
    uint32_t clustersFramesSofar;
    float diffVal[2] = {0.0, 0.0};

    for(i=0;i<FamitigProcObj->staticCfg.track.clusterCount;++i)
    {
        clustersFramesSofar = FamitigProcObj->staticCfg.globalVars.frameCnt-FamitigProcObj->staticCfg.track.frameClusterOrig[i];
        if(FamitigProcObj->staticCfg.track.flagHuman[i]==1 && clustersFramesSofar>=NUMFRAMES_T1 && FamitigProcObj->staticCfg.track.flagHumanCounter[i]<=2 && flag_noCordonOff_after_human==0)
        {
            zeroPos = nextIndexHistoryArray(&FamitigProcObj->staticCfg.track.frameHistory[i*NUM_FRAMES_HISTORY_STORED]);
            if(zeroPos==0)
            {
                zeroPos = NUM_FRAMES_HISTORY_STORED;
            }
            minMaxSubXY(&FamitigProcObj->staticCfg.track.frameHistory[i*NUM_FRAMES_HISTORY_STORED], zeroPos, diffVal,1);
            /*First cordoned track addition to temporary buffer*/
            if(FamitigProcObj->staticCfg.trackCordoned.clusterCountTemp==0)
            {   
                if(zeroPos>ZERO_POS_THRESH_1 && diffVal[0]<FamitigProcObj->staticCfg.tunableParams.t2Threshold && diffVal[1]<FamitigProcObj->staticCfg.tunableParams.t2Threshold && FamitigProcObj->staticCfg.track.centroid[i].y>0.5)
                {/*Add the cluster to temporary buffer if T2 not paseed and centroid has been formed for sometime*/
                    flag_add_cordon = 1;
                    {   
                        for(j=0;j<FamitigProcObj->staticCfg.trackCordoned.clusterCount;++j)
                        {
                            if(distanceBwPts(FamitigProcObj->staticCfg.track.centroid[i], FamitigProcObj->staticCfg.trackCordoned.centroid[j])<FamitigProcObj->staticCfg.tunableParams.cordonAreadist)
                            {
                                flag_add_cordon = 0;
                                break;
                            }
                        }
                    }
                    if(flag_add_cordon)
                    {   
                        clusterCountTemp = FamitigProcObj->staticCfg.trackCordoned.clusterCountTemp;
                        FamitigProcObj->staticCfg.trackCordoned.centroidTemp[clusterCountTemp].centTemp = FamitigProcObj->staticCfg.track.centroid[i];
                        FamitigProcObj->staticCfg.trackCordoned.centroidTemp[clusterCountTemp].countTimes = FamitigProcObj->staticCfg.trackCordoned.centroidTemp[clusterCountTemp].countTimes + 1;
                        FamitigProcObj->staticCfg.trackCordoned.centroidTemp[clusterCountTemp].cordonTempHold = CORDON_TEMP_HOLD;
                        FamitigProcObj->staticCfg.trackCordoned.clusterCountTemp = FamitigProcObj->staticCfg.trackCordoned.clusterCountTemp + 1;
                        FamitigProcObj->staticCfg.track.flagHuman[i] = 0;
                        FamitigProcObj->staticCfg.track.flagHumanCounter[i] = 0;
                    }
                }
            }
            else
            {   
                /* addition to temporary buffer if temp cordoned buffer has already existing track*/
                flag_add = 0;
                for(j=0;j<FamitigProcObj->staticCfg.trackCordoned.clusterCountTemp;++j)
                {
                    if(zeroPos>=ZERO_POS_THRESH_2 && diffVal[0]<FamitigProcObj->staticCfg.tunableParams.t2Threshold && diffVal[1]<FamitigProcObj->staticCfg.tunableParams.t2Threshold && FamitigProcObj->staticCfg.track.centroid[i].y>0.5)
                    {
                        if(distanceBwPts(FamitigProcObj->staticCfg.track.centroid[i], FamitigProcObj->staticCfg.trackCordoned.centroidTemp[j].centTemp)>FamitigProcObj->staticCfg.tunableParams.cordonAreadist)
                            flag_add = 1;
                        else
                        {
                            FamitigProcObj->staticCfg.trackCordoned.centroidTemp[j].countTimes = FamitigProcObj->staticCfg.trackCordoned.centroidTemp[j].countTimes+1;
                            FamitigProcObj->staticCfg.trackCordoned.centroidTemp[j].cordonTempHold = CORDON_TEMP_HOLD;
                            flag_add = 0;
                            break;
                        }
                    }
                }
                /*Check if track in cordoned area before adding*/
                if(flag_add)
                {
                    flag_add_cordon = 1;
                    for(j=0;j<FamitigProcObj->staticCfg.trackCordoned.clusterCount;++j)
                    {
                        if(distanceBwPts(FamitigProcObj->staticCfg.track.centroid[i], FamitigProcObj->staticCfg.trackCordoned.centroid[j])<FamitigProcObj->staticCfg.tunableParams.cordonAreadist)
                        {
                            flag_add_cordon = 0;
                            break;
                        }
                    }
                    if(flag_add_cordon && FamitigProcObj->staticCfg.trackCordoned.clusterCountTemp<NUM_CLUSTERS)
                    {   
                        clusterCountTemp = FamitigProcObj->staticCfg.trackCordoned.clusterCountTemp;
                        FamitigProcObj->staticCfg.trackCordoned.centroidTemp[clusterCountTemp].centTemp = FamitigProcObj->staticCfg.track.centroid[i];
                        FamitigProcObj->staticCfg.trackCordoned.centroidTemp[clusterCountTemp].countTimes = FamitigProcObj->staticCfg.trackCordoned.centroidTemp[clusterCountTemp].countTimes + 1;
                        FamitigProcObj->staticCfg.trackCordoned.centroidTemp[clusterCountTemp].cordonTempHold = CORDON_TEMP_HOLD;
                        FamitigProcObj->staticCfg.trackCordoned.clusterCountTemp = FamitigProcObj->staticCfg.trackCordoned.clusterCountTemp + 1;
                        FamitigProcObj->staticCfg.track.flagHuman[i] = 0;
                        FamitigProcObj->staticCfg.track.flagHumanCounter[i] = 0;
                    }
                }
            }
        }
    }

    /*Keep on reducing the count for cordoned clusters*/
    for(j=0;j<FamitigProcObj->staticCfg.trackCordoned.clusterCount;++j)
    {
        if(FamitigProcObj->staticCfg.trackCordoned.expirationCounter[j]!=0)
        {
            --FamitigProcObj->staticCfg.trackCordoned.expirationCounter[j];
        }
    }
    /*Add to cordoned list on final confirmation false alarms keep on coming like 2/3 in a span of "parameters.cordonTempHold" frames */
    for(i=0;i<FamitigProcObj->staticCfg.trackCordoned.clusterCountTemp;++i)
    {
        if(FamitigProcObj->staticCfg.trackCordoned.centroidTemp[i].countTimes>FamitigProcObj->staticCfg.tunableParams.numFalseAlarmsBeforeCordoning && FamitigProcObj->staticCfg.trackCordoned.clusterCount<NUM_CLUSTERS)
        {
            FamitigProcObj->staticCfg.trackCordoned.centroid[FamitigProcObj->staticCfg.trackCordoned.clusterCount] = FamitigProcObj->staticCfg.trackCordoned.centroidTemp[i].centTemp;
            FamitigProcObj->staticCfg.trackCordoned.expirationCounter[FamitigProcObj->staticCfg.trackCordoned.clusterCount] = NUMFRAMES_T2*10000;
            ++FamitigProcObj->staticCfg.trackCordoned.clusterCount;
            FamitigProcObj->staticCfg.trackCordoned.centroidTemp[i].cordonTempHold = 0;
        }
        if(FamitigProcObj->staticCfg.trackCordoned.centroidTemp[i].cordonTempHold!=0)
        {
            --FamitigProcObj->staticCfg.trackCordoned.centroidTemp[i].cordonTempHold;
        }
    }

    removeExpiredTrackCordonedClusters(&FamitigProcObj->staticCfg.trackCordoned);/*Remove expired clusters in cordoned area or temporary cordoned area on expiration*/
}

/**************************************************************************
 ************************famitigProc External APIs **************************
 **************************************************************************/

DPU_famitigProc_Handle DPU_famitigProc_init
(
    int32_t*    errCode
)
{
    famitigProcObj     *FamitigProcObj = NULL;
    //int32_t        status = SystemP_SUCCESS;

    *errCode = 0;

    /* Allocate Memory for famitigProc */
    FamitigProcObj = (famitigProcObj*)&gfamitigProcHeapMem;
    if(FamitigProcObj == NULL)
    {
        *errCode = DPU_FAMITIGPROC_ENOMEM;
        goto exit;
    }

    /* Initialize memory */
    memset((void *)FamitigProcObj, 0, sizeof(famitigProcObj));

exit:
    return ((DPU_famitigProc_Handle)FamitigProcObj);

}

int32_t DPU_famitigProc_config
(
        DPU_famitigProc_Handle  handle,
        DPU_famitigProc_Config  *pConfigIn
)
{
    int32_t  retVal = 0;

    famitigProcObj *FamitigProcObj = (famitigProcObj *)handle;

    if(FamitigProcObj == NULL)
    {
       retVal = DPU_FAMITIGPROC_EINVAL;
       goto exit;
    }

    /*Copy from pconfig to obj*/
    memcpy((void*)(&FamitigProcObj->staticCfg), (void *)(&pConfigIn->staticCfg), sizeof(DPU_famitigProc_StaticConfig));
    memcpy((void*)(&FamitigProcObj->res), (void *)(&pConfigIn->res), sizeof(DPU_famitigProc_HW_Resources));

    /* Reset file-scope variables */
    flag_human_counter            = 0;
    flag_human_counter_confirmed  = 0;
    flag_noCordonOff_after_human  = 0;
    falseAlarms                   = 0;
    falseAlarmFrameNo             = 1;
    memset(numMajPoints_perFrame, 0, sizeof(numMajPoints_perFrame));
    memset(numMinPoints_perFrame, 0, sizeof(numMinPoints_perFrame));
exit:
   return retVal;
}

int32_t DPU_famitigProc_process
(
    DPU_famitigProc_Handle      handle,
    DPU_famitigProc_OutParams   *outParams,
    uint32_t                    frameCounter,
    DPIF_PointCloudCartesianExt *cfarDetObjOut
)
{
    int32_t             retVal = 0;
    uint16_t            i,j;
    famitigProcObj      *FamitigProcObj;
    uint8_t flag_human=0, flag_human_confirmed=0;

    if (handle == NULL)
    {
        retVal = DPU_FAMITIGPROC_EINVAL;
        goto exit;
    }

    FamitigProcObj = (famitigProcObj *)handle;
    FamitigProcObj->staticCfg.globalVars.frameCnt = frameCounter;
    
    pointCloudAccumulation(FamitigProcObj, cfarDetObjOut);
    clusteringAndAssociation(FamitigProcObj);
    decisionLogic(FamitigProcObj);
    cordonOffZones(FamitigProcObj);
    /*Collective Logic to check which all cluters have passed T1/T2 for Possible/Confirmed human respectively*/
    for(i=0;i<FamitigProcObj->staticCfg.track.clusterCount;++i)
    {
        if(FamitigProcObj->staticCfg.track.flagHuman[i]==1)
        {
            flag_human=1;
            flag_human_counter = MAX(flag_human_counter, FamitigProcObj->staticCfg.track.flagHumanCounter[i]);
        }
        if(FamitigProcObj->staticCfg.track.flagHuman[i]==2)
        {
            flag_human_confirmed=2;
            flag_human_counter_confirmed = MAX(flag_human_counter, FamitigProcObj->staticCfg.track.flagHumanCounter[i]);
        }

        if(FamitigProcObj->staticCfg.track.flagHumanCounter[i]>0)
        {
            --FamitigProcObj->staticCfg.track.flagHumanCounter[i];
            if(FamitigProcObj->staticCfg.track.flagHumanCounter[i]==0)
                FamitigProcObj->staticCfg.track.flagHuman[i] = 0;
        }
    }

    if(flag_human || flag_human_counter>0)
    {
        outParams->famitig_output = 1;

        if(flag_human)
            flag_human_counter = NUMFRAMES_T1;
        else
            flag_human_counter = flag_human_counter-1;
    }

    if(flag_human_confirmed || flag_human_counter_confirmed>0)
    {
        outParams->famitig_output = 2;
        flag_noCordonOff_after_human = NO_CORDON_AFTER_HUMAN;
        if(flag_human_confirmed)
            flag_human_counter_confirmed = NUMFRAMES_T1*10;
        else
            flag_human_counter_confirmed = flag_human_counter_confirmed-1;
    }
    if(flag_noCordonOff_after_human>0)
    {
        flag_noCordonOff_after_human = flag_noCordonOff_after_human-1;
    }

    j=0;
    for(i=0;i<FamitigProcObj->staticCfg.track.clusterCount;++i)
    {
        outParams->centroid[j] = FamitigProcObj->staticCfg.track.centroid[i];
        outParams->state[j] = FamitigProcObj->staticCfg.track.flagHuman[i];
        ++j;
    }
    /* Send 112 as the state if its a plant and has been cordoned off*/
    for(i=0;i<FamitigProcObj->staticCfg.trackCordoned.clusterCount;++i)
    {
        outParams->centroid[j] = FamitigProcObj->staticCfg.trackCordoned.centroid[i];
        outParams->state[j] = 112;
        ++j;
    }
    outParams->clusterCount = j;

    if((flag_human || flag_human_confirmed) && ((frameCounter-falseAlarmFrameNo)>100||falseAlarmFrameNo==0))
    {
        ++falseAlarms;
        falseAlarmFrameNo = frameCounter;
    }

    outParams->falseAlarms = falseAlarms;


exit:
    return (retVal);
}

int32_t DPU_famitigProc_deinit(DPU_famitigProc_Handle handle)
{
    int32_t retVal = 0;
    if (handle == NULL)
    {
        retVal = DPU_FAMITIGPROC_EINVAL;
        goto exit;
    }

exit:
    return (retVal);
}

void assignFamClustersToZones(
    MPDProcObj         *mpdProcObj,
    motionTrackerLocal *zonesLocal,
    DPU_famitigProc_OutParams *famOutput)
{
    GTRACK_worldTransformParams worldTransformParams;
    uint32_t i, j;

    //Set transformation parameters
    memset((void *)&worldTransformParams, 0, sizeof(GTRACK_worldTransformParams));
    worldTransformParams.offsetZ = mpdProcObj->staticCfg.sceneryParams.sensorPosition.z;
    worldTransformParams.rotX.cosTheta = cos(mpdProcObj->staticCfg.sceneryParams.sensorOrientation.elevTilt * M_PI / 180);
    worldTransformParams.rotX.sinTheta = sin(mpdProcObj->staticCfg.sceneryParams.sensorOrientation.elevTilt * M_PI / 180);

    //Reset all zones
    for(i=0;i<mpdProcObj->staticCfg.sceneryParams.numVirtualZones;i++)
    {
        zonesLocal[i].hasConfirmedHuman = 0;
        zonesLocal[i].hasPossibleHuman = 0;
    }

    for(i=0;i<mpdProcObj->staticCfg.sceneryParams.numVirtualZones;i++)
    {
        uint8_t (*fun_ptr)(float *, void *) = mpdProcObj->staticCfg.sceneryParams.virtualZones[i].occupancy_fxn_ptr;
        uint8_t (*fun_args)(void *)         = mpdProcObj->staticCfg.sceneryParams.virtualZones[i].zone_boundaries_ptr;

        for(j=0;j<famOutput->clusterCount;j++)
        {
            if(mpdProcObj->staticCfg.famitigMode == 1 && (famOutput->state[i] == 1 || famOutput->state[i] == 2))
            {
                if ((*fun_ptr)((float *)&(famOutput->centroid[j]), fun_args) > 0)
                {
                    if(famOutput->state[j] == 1)
                    {
                        zonesLocal[i].hasPossibleHuman = 1;
                    }
                    else if(famOutput->state[j] == 2)
                    {
                        zonesLocal[i].hasConfirmedHuman = 1;
                    }
                }
            }
            else if(mpdProcObj->staticCfg.famitigMode == 2 && famOutput->state[i] == 2)
            {
                if ((*fun_ptr)((float *)&(famOutput->centroid[j]), fun_args) > 0)
                {
                    zonesLocal[i].hasConfirmedHuman = 1;
                }
            }
        }
    }
}

void stateMachineFamMode(
    MPDProcObj         *mpdProcObj,
    motionTrackerLocal *zonesLocal)
{
    uint8_t i;
    /* Presence detected state in a zone */
    const int STATE_EMPTY = 0, STATE_C_HUMAN = 2, STATE_P_HUMAN = 1;

    for(i=0;i<mpdProcObj->staticCfg.sceneryParams.numVirtualZones;i++)
    {
        switch (mpdProcObj->res.zones[i].state)
        {
            case STATE_EMPTY:
                if (zonesLocal[i].hasConfirmedHuman == 1)
                {
                    mpdProcObj->res.zones[i].state                  = STATE_C_HUMAN;
                    mpdProcObj->res.zones[i].famOccupied2emptyCount = 0;
                }
                else if (zonesLocal[i].hasPossibleHuman == 1)
                {
                    mpdProcObj->res.zones[i].state                  = STATE_P_HUMAN;
                    mpdProcObj->res.zones[i].famOccupied2emptyCount = 0;
                }
                break;

            case STATE_P_HUMAN:
                if (zonesLocal[i].hasConfirmedHuman == 1)
                {
                    mpdProcObj->res.zones[i].state                  = STATE_C_HUMAN;
                    mpdProcObj->res.zones[i].famOccupied2emptyCount = 0;
                }
                else if (zonesLocal[i].hasPossibleHuman == 1)
                {
                    mpdProcObj->res.zones[i].famOccupied2emptyCount = 0;
                }
                else
                {
                    (mpdProcObj->res.zones[i].famOccupied2emptyCount)++;
                    if ((int16_t)mpdProcObj->res.zones[i].famOccupied2emptyCount >= mpdProcObj->staticCfg.famOccupiedToEmpty)
                    {
                        mpdProcObj->res.zones[i].state = STATE_EMPTY;
                    }
                }
                break;

            case STATE_C_HUMAN:
                if (zonesLocal[i].hasConfirmedHuman == 1)
                {
                    mpdProcObj->res.zones[i].famOccupied2emptyCount = 0;
                }
                else if (zonesLocal[i].hasPossibleHuman == 1)
                {
                    mpdProcObj->res.zones[i].state                  = STATE_P_HUMAN;
                    mpdProcObj->res.zones[i].famOccupied2emptyCount = 0;
                }
                else
                {
                    (mpdProcObj->res.zones[i].famOccupied2emptyCount)++;
                    if ((int16_t)mpdProcObj->res.zones[i].famOccupied2emptyCount >= mpdProcObj->staticCfg.famOccupiedToEmpty)
                    {
                        mpdProcObj->res.zones[i].state = STATE_EMPTY;
                    }
                }
                break;

            default:
                break;
        }
    }
}

void fillZonesFamMode(
    MPDProcObj         *mpdProcObj,
    DPU_MpdProc_OutParams outParmsMpdproc)
{
    uint16_t           zoneIdx;
    uint16_t           byteIdx   = 1;
    uint8_t            bitCount  = 0;
    memset((void *)outParmsMpdproc.mpdZoneState, 0, (sizeof(uint8_t) * ((uint8_t)ceil(mpdProcObj->staticCfg.sceneryParams.numVirtualZones / 4.0)) + 1));
    /* The 0th index contains the number of zones processed */
    outParmsMpdproc.mpdZoneState[0] = mpdProcObj->staticCfg.sceneryParams.numVirtualZones;

    for (zoneIdx = 0; zoneIdx < mpdProcObj->staticCfg.sceneryParams.numVirtualZones; zoneIdx++)
    {
        outParmsMpdproc.mpdZoneState[byteIdx] |= (mpdProcObj->res.zones[zoneIdx].state << 2 * bitCount);
        bitCount++;
        if (bitCount == 4)
        {
            bitCount = 0;
            byteIdx++;
        }
    }
}

