#include "Itemset.h"
#include <iostream>
#include <iomanip>
using namespace std;


Itemset::Itemset()
{
	expectSupport = 0;
	frequentProb = 0;
	closedProb = 0;
	upperPound = 0;
	lowerPound = 0;
}

Itemset::Itemset(vector<int> is)
{
	items = is;
	expectSupport = 0;
	frequentProb = 0;
	closedProb = 0;
	upperPound = 0;
	lowerPound = 0;
}


Itemset::~Itemset()
{
}

int Itemset::getItemsSize() const{
	return (int)items.size();
}

int Itemset::getCount() const
{
	return (int)transactionList.size();
}

vector<int> Itemset::getItems() const{
	return items;
}

ostream& operator<<(ostream& output, Itemset& s)
{
	output << "Items: ";
	for (int i = 0; i < (int)s.items.size(); i++)
		output << s.items[i] << " ";
	//output << endl << "Count: " << s.getCount() << "\tExpectSupport: " << s.expectSupport << "\tFrequentProb: " << s.frequentProb << endl;
	output << endl << "Count: " << s.getCount() << "\tFrequentProb: " <<setprecision(6)<< s.frequentProb << "\tMaxFrequentProb: " << setprecision(6)<<s.MaxFProb << endl;
	//output << "LowerPound: " << s.lowerPound << "\tUpperPound: " << s.upperPound << endl;
	//output << "ClosedProb: " << s.closedProb << endl;
	//output << "TransactionList: ";
	//for(int i = 0; i < (int)s.transactionList.size(); i++)
	//	output << s.transactionList[i] << " ";
	return output;
}