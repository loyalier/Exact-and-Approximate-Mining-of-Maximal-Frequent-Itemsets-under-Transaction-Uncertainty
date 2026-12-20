#pragma once
#include <vector>
using namespace std;

class Itemset
{
	friend ostream& operator<<(ostream&, Itemset&);
public:
	Itemset();
	Itemset(vector<int>);
	~Itemset();

	int getCount() const;

	int getItemsSize() const;  //获取每一项集容量

	int getFirstItem() const;
	vector<int> getItems() const;  //获取每一项集元素

	vector<int> items;
	vector<int> transactionList;
	vector<int> next;
	vector<int> flagList;
	double expectSupport;
	double frequentProb;
	//double closedProb;
	//double upperPound;
	//double lowerPound;
    double MaxFProb;
};

