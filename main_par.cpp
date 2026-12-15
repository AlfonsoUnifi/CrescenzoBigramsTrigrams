#include <iostream>
#include <fstream>
#include <sstream>
#include <unordered_map>
#include <chrono>
#include <vector>
#include <omp.h>
using namespace std;
int main()
{
    fstream MyFileBuf;
    MyFileBuf.open("eng_news_2025_300K-sentences.txt", ios::in);
    ///Instaurazione hash map per ricavare e contare glii unigrams, i bigrams e i trigrams
    unordered_map<string,int> unigrams_char;
    unordered_map<string,int> bigrams_char;
    unordered_map<string,int> trigrams_char;
    unordered_map<string,int> unigrams_word;
    unordered_map<string,int> bigrams_word;
    unordered_map<string,int> trigrams_word;
    string line;
    vector<string>lines;
    while (std::getline(MyFileBuf, line))
    {
        lines.push_back(std::move(line));
    }
    vector<string>cleaned_lines(lines.size());
    auto start = std::chrono::steady_clock::now();
    int p=12;
    omp_set_num_threads(p);
#pragma omp parallel
    {
        string clean;
        string sentence;
        size_t tab_pos;
#pragma omp for schedule(guided,128)
        for (size_t i=0;i<cleaned_lines.size();++i){
            clean.clear();
            tab_pos = lines[i].find('\t'); ///Trovo il simbolo di tabulazione per eliminarlo
            if (tab_pos != string::npos)
            {
                sentence = lines[i].substr(tab_pos + 1);
                for (size_t j=0;j<sentence.length();j++)
                    if ((sentence[j]>='A' && sentence[j]<='Z')||(sentence[j]>='a' && sentence[j]<='z'))
                        clean += static_cast<char>(tolower(sentence[j])); ///Rendo le maiuscole minuscole
                    else if (sentence[j]==' ' && !clean.empty() && clean.back() != ' ') //Aggiungo gli spazi
                        clean+=' ';
                    else if (sentence[j]>='0' && sentence[j]<='9') ///Tengo conto dei numeri
                        clean +=sentence[j];
                if (!clean.empty() && clean.back() == ' ') //Elimino eventuale spazio in fondo
                    clean.pop_back();
            }
            cleaned_lines[i]=std::move(clean);
        }
#pragma omp single
        {
            auto end = std::chrono::steady_clock::now();
            auto ms = chrono::duration_cast<chrono::milliseconds>(end - start);
            cout<<"tempo per normalizzare dataset: "<<ms<<endl;
            start=std::chrono::steady_clock::now();
        }
        unordered_map<string,int> local_unigrams_char;
        unordered_map<string,int> local_bigrams_char;
        unordered_map<string,int> local_trigrams_char;
#pragma omp for schedule(guided,128) 
        for (size_t i=0;i<cleaned_lines.size();++i)
        {
            const string & c = cleaned_lines[i];
            for (size_t j=0;j<c.length();++j)
            {
                local_unigrams_char[c.substr(j,1)]++;
                if (j+1<c.length())
                    local_bigrams_char[c.substr(j,2)]++;
                if (j+2<c.length())
                    local_trigrams_char[c.substr(j,3)]++;
            }
        }
#pragma omp critical
        {
            for (const auto & it : local_unigrams_char) unigrams_char[it.first]+=it.second;
            for (const auto & it : local_bigrams_char) bigrams_char[it.first]+=it.second;
            for (const auto & it : local_trigrams_char) trigrams_char[it.first]+=it.second;
        }
#pragma omp single
{
    auto end = std::chrono::steady_clock::now();
    auto ms = chrono::duration_cast<chrono::milliseconds>(end - start);
    cout<<"tempo per ricavare unigrams,bigrams e trigrams di caratteri: "<<ms<<endl;
    start=std::chrono::steady_clock::now();
}
        unordered_map<string,int> local_unigrams_word;
        unordered_map<string,int> local_bigrams_word;
        unordered_map<string,int> local_trigrams_word;
#pragma omp for schedule(guided,128) 
        for (size_t i=0;i<cleaned_lines.size();++i)
        {
            string word,unigram_string,bigram_string,trigrams_string,prev1,prev2;
            int wordCount=0;
            prev1.clear();
            prev2.clear();
            word.clear();
            const string & c = cleaned_lines[i];
            for (size_t j=0;j<=c.length();++j)
            {
                if (j==c.length()||c[j]==' '){
                    if (!word.empty()){
                        wordCount++;
                        local_unigrams_word[word]++;
                        if (wordCount>=2)
                        {
                            bigram_string=prev1;
                            bigram_string+=' ';
                            bigram_string+=word;
                            local_bigrams_word[bigram_string]++;
                        }
                        if (wordCount>=3)
                        {
                            trigrams_string=prev2;
                            trigrams_string+=' ';
                            trigrams_string+=prev1;
                            trigrams_string+=' ';
                            trigrams_string+=word;
                            local_trigrams_word[trigrams_string]++;
                        }
                        prev2=prev1;
                        prev1=word;
                        word.clear();
                    }
                }else if (c[j]!=' '){
                    word+=c[j];
                }
            }
        }
#pragma omp critical
        {
            for (const auto & it : local_unigrams_word) unigrams_word[it.first]+=it.second;
            for (const auto & it : local_bigrams_word) bigrams_word[it.first]+=it.second;
            for (const auto & it : local_trigrams_word) trigrams_word[it.first]+=it.second;
        }
#pragma omp single
{
    auto end = std::chrono::steady_clock::now();
    auto ms = chrono::duration_cast<chrono::milliseconds>(end - start);
    cout<<"tempo per ricavare unigrams, bigrams e trigrams di parole: "<<ms<<endl;
}
    }
    vector<pair<string,double>> bigrams_char_vector(bigrams_char.size());
    vector<pair<string,int>> bigram_counts_char(bigrams_char.begin(),bigrams_char.end());
    vector<pair<string,double>> trigrams_char_vector(trigrams_char.size());
    vector<pair<string,int>> trigram_counts_char(trigrams_char.begin(),trigrams_char.end());
    vector<pair<string,double>> bigrams_word_vector(bigrams_word.size());
    vector<pair<string,int>> bigram_counts_words(bigrams_word.begin(),bigrams_word.end());
    vector<pair<string,double>> trigrams_word_vector(trigrams_word.size());
    vector<pair<string,int>> trigram_counts_words(trigrams_word.begin(),trigrams_word.end());
    start=std::chrono::steady_clock::now();
#pragma omp parallel
    {
#pragma omp for schedule(guided,128) 
        for (int i=0;i<bigram_counts_char.size();++i)
        {
            string prefix;
            const string& bg=bigram_counts_char[i].first;
            int bg_count=bigram_counts_char[i].second;
            double prob=0.0;
            prefix=bg.substr(0,1);
            auto it=unigrams_char.find(prefix);
            if (it!=unigrams_char.end()&&it->second>0)
                prob=static_cast<double>(bg_count)/it->second;
            bigrams_char_vector[i]={bg,prob};
        }

#pragma omp for schedule(guided,128)
        for (int i=0;i<trigram_counts_char.size();++i)
        {
            string prefix;
            const string& tg=trigram_counts_char[i].first;
            int tg_count=trigram_counts_char[i].second;
            double prob=0.0;
            prefix=tg.substr(0,2);
            auto it=bigrams_char.find(prefix);
            if (it!=bigrams_char.end()&&it->second>0)
                prob=static_cast<double>(tg_count)/it->second;
            trigrams_char_vector[i]={tg,prob};
        }
#pragma omp single
        {
            auto end=std::chrono::steady_clock::now();
            auto elaborate_time = chrono::duration_cast<chrono::microseconds>(end - start);
            cout<<"Tempo per calcolare probabilità condizionate dati biagram e trigram di caratteri: "<<elaborate_time<<endl;
            start=std::chrono::steady_clock::now();
        }
        ///Calcolo le probabiltà condizionate di una parola dato un bigram di parole
#pragma omp for schedule(guided,128) 
        for (int i=0;i<bigram_counts_words.size();++i)
        {
            string prefix;
            const string& bg=bigram_counts_words[i].first;
            int bg_count=bigram_counts_words[i].second;
            size_t pos=bg.find(' ');
            double prob=0.0;
            if (pos!=string::npos)
            {
                prefix=bg.substr(0,pos);
                auto it=unigrams_word.find(prefix);
                if (it!=unigrams_word.end()&&it->second>0)
                    prob=static_cast<double>(bg_count)/it->second;
            }
            bigrams_word_vector[i]={bg,prob};
        }
        ///Calcolo le probabiltà condizionate di una parola dato un trigram di parole
#pragma omp for schedule(guided,128) 
        for (int i=0;i<trigram_counts_words.size();++i)
        {
            string prefix;
            const string& tg=trigram_counts_words[i].first;
            int tg_count=trigram_counts_words[i].second;
            size_t pos=tg.rfind(' ');
            double prob=0.0;
            if (pos!=string::npos)
            {
                prefix=tg.substr(0,pos);
                auto it=bigrams_word.find(prefix);
                if (it!=bigrams_word.end()&&it->second>0)
                    prob=static_cast<double>(tg_count)/it->second;
            }
            trigrams_word_vector[i]={tg,prob};
        }
    }
    auto end=std::chrono::steady_clock::now();
    auto elaborate_time = chrono::duration_cast<chrono::milliseconds>(end - start);
    cout<<"Tempo per calcolare probabilità condizionate dati bigrams e trigrams di parole: "<<elaborate_time<<endl;
    cout << "=== Bigrammi caratteri (primi 10) ===" << endl;
    int printed=0;
    for (const auto& it : bigrams_char)
    {
        cout << it.first << " -> " << it.second << endl;
        if (++printed==10) break;
    }
    printed=0;
    cout << "=== Trigrammi caratteri (primi 10) ===" << endl;
    for (const auto& it : trigrams_char)
    {
        cout << it.first << " -> " << it.second << endl;
        if (++printed==10) break;
    }
    printed=0;
    cout << "=== Bigrammi parole (primi 10) ===" << endl;
    for (const auto& it : bigrams_word)
    {
        cout << it.first << " -> " << it.second << endl;
        if (++printed==10) break;
    }
    printed=0;
    cout << "=== Trigrammi parole (primi 10) ===" << endl;
    for (const auto& it : trigrams_word)
    {
        cout << it.first << " -> " << it.second << endl;
        if (++printed==10) break;
    }
    printed=0;
    string w1,w2,w3,c1,c2,c3,prefix;
    size_t pos;
    cout<<"===Probabilità condizionate di un carattere dato un biagram di caratteri==="<<endl;
    for (auto & i : bigrams_char_vector)
    {
        c1=i.first.substr(0,1);
        c2=i.first.substr(1,1);
        cout<<"p("<<c2<<"|"<<c1<<")="<<i.second<<endl;
        if (++printed==10) break;
    }
    printed=0;
    cout<<"===Probabilità condizionate di un carattere dato un trigram di caratteri==="<<endl;
    for (auto & i : trigrams_char_vector)
    {
        prefix=i.first.substr(0,2);
        c3=i.first.substr(2,1);
        cout<<"p("<<c3<<"|"<<prefix<<")="<<i.second<<endl;
        if (++printed==10) break;
    }
    printed=0;
    cout<<"===Probabilità condizionate di una parola dato un bigram di parole==="<<endl;
    for (auto & i : bigrams_word_vector)
    {
        pos=i.first.find(' ');
        w1=i.first.substr(0,pos);
        w2=i.first.substr(pos+1);
        cout<<"p("<<w2<<"|"<<w1<<")="<<i.second<<endl;
        if (++printed==10) break;
    }
    printed=0;
    cout<<"===Probabilità condizionate di una parola dato un trigram di parole==="<<endl;
    for (auto & i : trigrams_word_vector)
    {
        pos=i.first.rfind(' ');
        prefix=i.first.substr(0,pos);
        w3=i.first.substr(pos+1);
        cout<<"p("<<w3<<"|"<<prefix<<")="<<i.second<<endl;
        if (++printed==10) break;
    }
    MyFileBuf.close();
    return 0;
}