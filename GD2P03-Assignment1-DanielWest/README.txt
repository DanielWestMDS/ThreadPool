Made for visual studio 2019

Press 'S' to save image to main file. 
Left click to go to next image.

I'm using m_queueMutex and a unique lock to both check if the queue is empty and count the remaining tasks. The queue can still be empty while having remaining tasks while the tasks finished so I check this with the unique lock because the data might corrupt if I try to access the data at the same time a task is being processed. 