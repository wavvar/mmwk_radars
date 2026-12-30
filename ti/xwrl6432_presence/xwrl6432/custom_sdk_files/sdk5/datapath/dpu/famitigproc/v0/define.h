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

#define SEPERATE_CLUSTERS_BY_RANGE /* Point clustering separated by range (uses Y value if undefined) */

#define NUM_FRAMES_ACCUMULATED 5       /*Number of frames accumulated for clustering*/
#define NUM_CLUSTERS 10                /*Number of clusters that will be tracked*/
#define NUM_FRAMES_HISTORY_STORED 40   /*Number of frames for which the cluster history will be stored*/
#define CORDON_TEMP_HOLD 3600          /*Number of frames to be held while cordoning off*/
#define NUMFRAMES_T1 15
#define NUMFRAMES_T2 25

// DBSCAN Parameters for FAM DPU (3-levels of dBScan in 3-zones) - mode 3
/*DISTMIN-refers to least distance minimum, DISTBW - Between distance, DISTMAX - Greatest distance max*/
#define DBSCAN_DISTMIN3 0.4
#define DBSCAN_PTSMIN3 5
#define DBSCAN_DISTBW3 0.5
#define DBSCAN_PTSBW3 5
#define DBSCAN_DISTMAX3 0.6
#define DBSCAN_PTSMAX3 3

// DBSCAN Parameters for FAM DPU (3-levels of dBScan in 3-zones) - mode 2
/*DISTMIN-refers to least distance minimum, DISTBW - Between distance, DISTMAX - Greatest distance max*/
#define DBSCAN_DISTMIN2 0.4
#define DBSCAN_PTSMIN2 4
#define DBSCAN_DISTBW2 0.5
#define DBSCAN_PTSBW2 3
#define DBSCAN_DISTMAX2 0.6
#define DBSCAN_PTSMAX2 2

#define NO_CORDON_AFTER_HUMAN 100

#define ZERO_POS_THRESH_1 5
#define ZERO_POS_THRESH_2 10

#define TUNABLEPARAMS_DIST_DBSCAN_CLUSTER_DISTMAX 8      // DBSCAN zone 3 > 8m
#define TUNABLEPARAMS_DIST_DBSCAN_CLUSTER_DISTMIN 2      // DBSCAN zone 1 > 2m, DBSCAN zone 2 >2m & <8m
#define TUNABLEPARAMS_T1_THRESHOLD 0.5                   // Test T1 threshold for possible human
#define TUNABLEPARAMS_T2_THRESHOLD 1.0                   // Test T2 threshold for confirmed human
#define TUNABLEPARAMS_TCORDON_THRESHOLD 1.4              // Larger movement for human detection in cordoned area
#define TUNABLEPARAMS_CORDONAREA_DIST 2.2                // Cordon area radius set for centroid
#define TUNABLEPARAMS_NUMFALSEALARMS_BEFORECORDONING 2   // Number of false alarms before cordoning that area

#define NUMPTS_MAJOR_MOTION 25                           //Maximum number of major motion points allowed
#define NUMPTS_MINOR_MOTION 25                           //Maximum number of minoor motion points allowed
