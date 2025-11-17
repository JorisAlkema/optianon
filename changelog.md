v0.1
For making a baseline:
./optianon ../datasets/calls.csv | grep -v '^Time passed:' > ../tests/calls_baseline.out 
Filter out time passed....

later when we are making alritghm changed this test will fail, we will fix that then