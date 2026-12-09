#!/bin/sh
#This scripts take two arguments. The first argument is the path to the directory and the second Argument is the search String
#Author: Muhammad Sufyan Raza



#Save the argument into readable Variables
FILESDIR=$1
SEARCHSTR=$2


#Check if the number of arguments are Correct
if [ $# != 2 ] 
then
    echo "Incorrect number of Arguments, Please pass 2 Arguments 1)the File Directory 2)the Search string"
    exit 1

fi

#Check if the input path is valid
if [ -d "$FILESDIR" ]
then
	echo "Directory exists"
else
	echo "Incorrect Directory. The specified Directory doesn't exists"
	exit 1
fi


# Search the  keyword in the given directory
FILESNUM=$(grep -r -l  "$SEARCHSTR" "$FILESDIR" | wc -l)
LINENUM=$(grep -r  "$SEARCHSTR" "$FILESDIR" | wc -l)

#Print the output
echo "The number of files are $FILESNUM and the number of matching lines are $LINENUM "

