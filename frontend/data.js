/* Reference lists for the dropdowns. Edit freely - nothing else depends on them.
 *
 * Branches : B.Tech / B.Arch programmes of NIT Calicut (nitc.ac.in)
 * States / districts : Wikipedia "List of districts in India"
 *                      (802 districts as of 9 December 2025; Census/Govt names)
 */

const BRANCHES = [
  ["CSE",  "Computer Science & Engineering"],
  ["ECE",  "Electronics & Communication Engineering"],
  ["EEE",  "Electrical & Electronics Engineering"],
  ["ME",   "Mechanical Engineering"],
  ["CE",   "Civil Engineering"],
  ["CHE",  "Chemical Engineering"],
  ["BT",   "Biotechnology"],
  ["MSE",  "Materials Science & Engineering"],
  ["PE",   "Production Engineering"],
  ["EP",   "Engineering Physics"],
  ["EN",   "Energy Engineering"],
  ["ARCH", "Architecture (B.Arch)"],
  ["MNC",  "Mathematics & Computing (Dual Degree)"],
];

const FLOORS = [
  "MLH 0", "MLH 1", "MLH 2", "MLH 3", "MLH 4", "MLH 5", "MLH 6", "MLH 7", "MLH 8", "MLH 9",
  "LH1", "LH2", "LH3", "LH4",
];

const STATES = {
  "Andhra Pradesh": "Alluri Sitharama Raju,Anakapalli,Ananthapuramu,Annamayya,Bapatla,Chittoor,Dr. B.R. Ambedkar Konaseema,East Godavari,Eluru,Guntur,Kakinada,Krishna,Kurnool,Markapuram,Nandyal,Nellore,NTR,Palnadu,Parvathipuram Manyam,Polavaram,Prakasam,Srikakulam,Sri Sathya Sai,Tirupati,Visakhapatnam,Vizianagaram,West Godavari,YSR Kadapa",
  "Arunachal Pradesh": "Anjaw,Bichom,Changlang,East Kameng,East Siang,Kamle,Keyi Panyor,Kra Daadi,Kurung Kumey,Lepa Rada,Lohit,Longding,Lower Dibang Valley,Lower Siang,Lower Subansiri,Namsai,Pakke-Kessang,Papum Pare,Shi Yomi,Siang,Tawang,Tirap,Upper Dibang Valley,Upper Siang,Upper Subansiri,West Kameng,West Siang",
  "Assam": "Bajali,Baksa,Barpeta,Biswanath,Bongaigaon,Cachar,Charaideo,Chirang,Darrang,Dhemaji,Dhubri,Dibrugarh,Dima Hasao,Goalpara,Golaghat,Hailakandi,Hojai,Jorhat,Kamrup,Kamrup Metropolitan,Karbi Anglong,Karimganj,Kokrajhar,Lakhimpur,Majuli,Morigaon,Nagaon,Nalbari,Sivasagar,Sonitpur,South Salmara-Mankachar,Tamulpur,Tinsukia,Udalguri,West Karbi Anglong",
  "Bihar": "Araria,Arwal,Aurangabad,Banka,Begusarai,Bhagalpur,Bhojpur,Buxar,Darbhanga,East Champaran,Gaya,Gopalganj,Jamui,Jehanabad,Kaimur,Katihar,Khagaria,Kishanganj,Lakhisarai,Madhepura,Madhubani,Munger,Muzaffarpur,Nalanda,Nawada,Patna,Purnia,Rohtas,Saharsa,Samastipur,Saran,Sheikhpura,Sheohar,Sitamarhi,Siwan,Supaul,Vaishali,West Champaran",
  "Chhattisgarh": "Balod,Baloda Bazar,Balrampur-Ramanujganj,Bastar,Bemetara,Bijapur,Bilaspur,Dantewada,Dhamtari,Durg,Gariaband,Gaurela-Pendra-Marwahi,Janjgir-Champa,Jashpur,Kabirdham,Kanker,Khairagarh-Chhuikhadan-Gandai,Kondagaon,Korba,Korea,Mahasamund,Manendragarh-Chirmiri-Bharatpur,Mohla-Manpur-Ambagarh Chowki,Mungeli,Narayanpur,Raigarh,Raipur,Rajnandgaon,Sakti,Sarangarh-Bilaigarh,Sukma,Surajpur,Surguja",
  "Goa": "Kushavati,North Goa,South Goa",
  "Gujarat": "Ahmedabad,Amreli,Anand,Aravalli,Banaskantha,Bharuch,Bhavnagar,Botad,Chhota Udaipur,Dahod,Dang,Devbhumi Dwarka,Gandhinagar,Gir Somnath,Jamnagar,Junagadh,Kheda,Kutch,Mahisagar,Mehsana,Morbi,Narmada,Navsari,Panchmahal,Patan,Porbandar,Rajkot,Sabarkantha,Surat,Surendranagar,Tapi,Vadodara,Valsad,Vav-Tharad",
  "Haryana": "Ambala,Bhiwani,Charkhi Dadri,Faridabad,Fatehabad,Gurugram,Hansi,Hisar,Jhajjar,Jind,Kaithal,Karnal,Kurukshetra,Mahendragarh,Nuh,Palwal,Panchkula,Panipat,Rewari,Rohtak,Sirsa,Sonipat,Yamunanagar",
  "Himachal Pradesh": "Bilaspur,Chamba,Hamirpur,Kangra,Kinnaur,Kullu,Lahaul and Spiti,Mandi,Shimla,Sirmaur,Solan,Una",
  "Jharkhand": "Bokaro,Chatra,Deoghar,Dhanbad,Dumka,East Singhbhum,Garhwa,Giridih,Godda,Gumla,Hazaribagh,Jamtara,Khunti,Koderma,Latehar,Lohardaga,Pakur,Palamu,Ramgarh,Ranchi,Sahibganj,Seraikela-Kharsawan,Simdega,West Singhbhum",
  "Karnataka": "Bagalkot,Ballari,Bangalore Rural,Bangalore Urban,Belagavi,Bengaluru South,Bidar,Chamarajanagar,Chikkaballapur,Chikmagalur,Chitradurga,Dakshina Kannada,Davanagere,Dharwad,Gadag,Hassan,Haveri,Kalaburagi,Kodagu,Kolar,Koppal,Mandya,Mysore,Raichur,Shimoga,Tumakuru,Udupi,Uttara Kannada,Vijayanagara,Vijayapura,Yadgir",
  "Kerala": "Alappuzha,Ernakulam,Idukki,Kannur,Kasaragod,Kollam,Kottayam,Kozhikode,Malappuram,Palakkad,Pathanamthitta,Thiruvananthapuram,Thrissur,Wayanad",
  "Madhya Pradesh": "Agar Malwa,Alirajpur,Anuppur,Ashoknagar,Balaghat,Barwani,Betul,Bhind,Bhopal,Burhanpur,Chhatarpur,Chhindwara,Damoh,Datia,Dewas,Dhar,Dindori,Guna,Gwalior,Harda,Hoshangabad,Indore,Jabalpur,Jhabua,Katni,Khandwa,Khargone,Maihar,Mandla,Mandsaur,Mauganj,Morena,Narsinghpur,Neemuch,Niwari,Pandhurna,Panna,Raisen,Rajgarh,Ratlam,Rewa,Sagar,Satna,Sehore,Seoni,Shahdol,Shajapur,Sheopur,Shivpuri,Sidhi,Singrauli,Tikamgarh,Ujjain,Umaria,Vidisha",
  "Maharashtra": "Ahmednagar,Akola,Amravati,Aurangabad,Beed,Bhandara,Buldhana,Chandrapur,Dhule,Gadchiroli,Gondia,Hingoli,Jalgaon,Jalna,Kolhapur,Latur,Mumbai City,Mumbai Suburban,Nagpur,Nanded,Nandurbar,Nashik,Osmanabad,Palghar,Parbhani,Pune,Raigad,Ratnagiri,Sangli,Satara,Sindhudurg,Solapur,Thane,Wardha,Washim,Yavatmal",
  "Manipur": "Bishnupur,Chandel,Churachandpur,Imphal East,Imphal West,Jiribam,Kakching,Kamjong,Kangpokpi,Noney,Pherzawl,Senapati,Tamenglong,Tengnoupal,Thoubal,Ukhrul",
  "Meghalaya": "East Garo Hills,East Jaintia Hills,East Khasi Hills,Eastern West Khasi Hills,North Garo Hills,Ri Bhoi,South Garo Hills,South West Garo Hills,South West Khasi Hills,West Garo Hills,West Jaintia Hills,West Khasi Hills",
  "Mizoram": "Aizawl,Champhai,Hnahthial,Khawzawl,Kolasib,Lawngtlai,Lunglei,Mamit,Saiha,Saitual,Serchhip",
  "Nagaland": "Chümoukedima,Dimapur,Kiphire,Kohima,Longleng,Mokokchung,Mon,Niuland,Noklak,Peren,Phek,Shamator,Tseminyü,Tuensang,Wokha,Zunheboto",
  "Odisha": "Angul,Balangir,Balasore,Bargarh,Bhadrak,Boudh,Cuttack,Debagarh,Dhenkanal,Gajapati,Ganjam,Jagatsinghpur,Jajpur,Jharsuguda,Kalahandi,Kandhamal,Kendrapara,Kendujhar,Khordha,Koraput,Malkangiri,Mayurbhanj,Nabarangpur,Nayagarh,Nuapada,Puri,Rayagada,Sambalpur,Subarnapur,Sundargarh",
  "Punjab": "Amritsar,Barnala,Bathinda,Faridkot,Fatehgarh Sahib,Fazilka,Firozpur,Gurdaspur,Hoshiarpur,Jalandhar,Kapurthala,Ludhiana,Malerkotla,Mansa,Moga,Pathankot,Patiala,Rupnagar,Sahibzada Ajit Singh Nagar,Sangrur,Shahid Bhagat Singh Nagar,Sri Muktsar Sahib,Tarn Taran",
  "Rajasthan": "Ajmer,Alwar,Balotra,Banswara,Baran,Barmer,Beawar,Bharatpur,Bhilwara,Bikaner,Bundi,Chittorgarh,Churu,Dausa,Deeg,Dholpur,Didwana Kuchaman,Dungarpur,Hanumangarh,Jaipur,Jaisalmer,Jalore,Jhalawar,Jhunjhunu,Jodhpur,Karauli,Khairthal-Tijara,Kota,Kotputli-Behror,Nagaur,Pali,Phalodi,Pratapgarh,Rajsamand,Salumbar,Sawai Madhopur,Sikar,Sirohi,Sri Ganganagar,Tonk,Udaipur",
  "Sikkim": "Gangtok,Gyalshing,Mangan,Namchi,Pakyong,Soreng",
  "Tamil Nadu": "Ariyalur,Chengalpattu,Chennai,Coimbatore,Cuddalore,Dharmapuri,Dindigul,Erode,Kallakurichi,Kanchipuram,Kanyakumari,Karur,Krishnagiri,Madurai,Mayiladuthurai,Nagapattinam,Namakkal,Nilgiris,Perambalur,Pudukkottai,Ramanathapuram,Ranipet,Salem,Sivaganga,Tenkasi,Thanjavur,Theni,Thoothukudi,Tiruchirappalli,Tirunelveli,Tirupattur,Tiruppur,Tiruvallur,Tiruvannamalai,Tiruvarur,Vellore,Viluppuram,Virudhunagar",
  "Telangana": "Adilabad,Bhadradri Kothagudem,Hanamkonda,Hyderabad,Jagtial,Jangaon,Jayashankar Bhupalpally,Jogulamba Gadwal,Kamareddy,Karimnagar,Khammam,Kumuram Bheem Asifabad,Mahabubabad,Mahbubnagar,Mancherial,Medak,Medchal-Malkajgiri,Mulugu,Nagarkurnool,Nalgonda,Narayanpet,Nirmal,Nizamabad,Peddapalli,Rajanna Sircilla,Ranga Reddy,Sangareddy,Siddipet,Suryapet,Vikarabad,Wanaparthy,Warangal,Yadadri Bhuvanagiri",
  "Tripura": "Dhalai,Gomati,Khowai,North Tripura,Sepahijala,South Tripura,Unakoti,West Tripura",
  "Uttar Pradesh": "Agra,Aligarh,Ambedkar Nagar,Amethi,Amroha,Auraiya,Ayodhya,Azamgarh,Bagpat,Bahraich,Ballia,Balrampur,Banda,Barabanki,Bareilly,Basti,Bhadohi,Bijnor,Budaun,Bulandshahr,Chandauli,Chitrakoot,Deoria,Etah,Etawah,Farrukhabad,Fatehpur,Firozabad,Gautam Buddha Nagar,Ghaziabad,Ghazipur,Gonda,Gorakhpur,Hamirpur,Hapur,Hardoi,Hathras,Jalaun,Jaunpur,Jhansi,Kannauj,Kanpur Dehat,Kanpur Nagar,Kasganj,Kaushambi,Kushinagar,Lakhimpur Kheri,Lalitpur,Lucknow,Maharajganj,Mahoba,Mainpuri,Mathura,Mau,Meerut,Mirzapur,Moradabad,Muzaffarnagar,Pilibhit,Pratapgarh,Prayagraj,Raebareli,Rampur,Saharanpur,Sambhal,Sant Kabir Nagar,Shahjahanpur,Shamli,Shravasti,Siddharthnagar,Sitapur,Sonbhadra,Sultanpur,Unnao,Varanasi",
  "Uttarakhand": "Almora,Bageshwar,Chamoli,Champawat,Dehradun,Haridwar,Nainital,Pauri Garhwal,Pithoragarh,Rudraprayag,Tehri Garhwal,Udham Singh Nagar,Uttarkashi",
  "West Bengal": "Alipurduar,Bankura,Birbhum,Cooch Behar,Dakshin Dinajpur,Darjeeling,Hooghly,Howrah,Jalpaiguri,Jhargram,Kalimpong,Kolkata,Maldah,Murshidabad,Nadia,North 24 Parganas,Paschim Bardhaman,Paschim Medinipur,Purba Bardhaman,Purba Medinipur,Purulia,South 24 Parganas,Uttar Dinajpur",
};

const UNION_TERRITORIES = {
  "Andaman and Nicobar Islands": "Nicobar,North and Middle Andaman,South Andaman",
  "Chandigarh": "Chandigarh",
  "Dadra and Nagar Haveli and Daman and Diu": "Dadra and Nagar Haveli,Daman,Diu",
  "Delhi": "Central Delhi,East Delhi,New Delhi,North Delhi,North East Delhi,North West Delhi,Shahdara,South Delhi,South East Delhi,South West Delhi,West Delhi",
  "Jammu and Kashmir": "Anantnag,Bandipore,Baramulla,Budgam,Doda,Ganderbal,Jammu,Kathua,Kishtwar,Kulgam,Kupwara,Poonch,Pulwama,Rajouri,Ramban,Reasi,Samba,Shopian,Srinagar,Udhampur",
  "Ladakh": "Changthang,Drass,Kargil,Leh,Nubra,Sankoo,Sham,Zanskar",
  "Lakshadweep": "Lakshadweep",
  "Puducherry": "Karaikal,Mahé,Puducherry,Yanam",
};

/* split the compact strings into arrays: DISTRICTS["Kerala"] -> [...] */
const DISTRICTS = {};
for (const group of [STATES, UNION_TERRITORIES])
  for (const [name, list] of Object.entries(group))
    DISTRICTS[name] = list.split(",");
