"""guides.py - user guides: the app guide, one guide per module, a short help text for every action,
and the forecasting guide / worked examples. All of them are Results, so the window shows them nicely."""
from .result import Result

# --------------------------------------------------------------------------------- app guide
def app_guide_result():
    r = Result("MacroLens User Guide", "Getting started", file_base="Guide_GettingStarted")
    r.heading("What is MacroLens?")
    r.text("MacroLens is a Pakistan macroeconomic analysis portal. You enter GDP, price and other yearly data once, "
           "and every module (inflation, trade, saving, forecasting, reports...) calculates from the same data. "
           "Everything is about Pakistan.")
    r.heading("Starting and moving around")
    for s in ["Type your name on the login screen, choose a colour theme (you can change it later from the top bar) "
              "and press Continue.",
              "The sidebar on the left lists the modules: Dashboard, GDP Management, Inflation, Other Economic "
              "Analysis, Relationship Analysis, Data Management, DSA Laboratory, "
              "Reports and Formulas.",
              "Click a module to see its cards. Click a card to open it. Every module page has a User Guide button, "
              "and every input window starts with a short 'how to use this' text.",
              "The Back button (or the Escape key) goes one step back."]:
        r.text("- " + s)
    r.heading("How data gets in")
    for s in ["GDP: GDP Management > Nominal GDP or Real GDP. Type the full amount, or add it sector by sector "
              "(Consumption, Investment, Government, Exports, Imports). Real GDP also needs a base year.",
              "Simple inputs (population, unemployment, tax revenue, transfers, government revenue...): "
              "Data Management > Edit Simple Inputs.",
              "CSV files: Data Management > Load CSV File (two columns: year,value).",
              "Prices for the CPI: Inflation > Consumer Price Index (CPI).",
              "Just want to try the program? Data Management > Load Demo Data fills it with ILLUSTRATIVE numbers "
              "(not official statistics)."]:
        r.text("- " + s)
    r.heading("What happens when you run a calculation")
    r.text("1. Fill in the small input window (for example the year) and press Run.\n"
           "2. If a number is missing, MacroLens asks for it on the spot and saves it - a missing number is never "
           "treated as zero.\n"
           "3. The program asks 'Save this result to a file?' - choose Yes or No.\n"
           "4. A result screen always appears with the full details. Press OK to close it.")
    r.heading("Saving and undo")
    r.text("- Changes you make are kept in memory. Use Data Management > Save Data File Now (the program also asks when "
           "you exit).\n"
           "- Data Management > Undo Last Change reverses your last edit, including a deleted year.\n"
           "- Saved data, settings and history live in the data folder; saved results and reports live in data/reports.")
    r.note("A forecast or ranking is only as good as the data behind it. Check Data Management > Completeness Check.")
    return r


# --------------------------------------------------------------------------------- module guides
MODULE_GUIDES = {
    "gdp": dict(
        title="GDP Management",
        purpose="Enter nominal and real GDP and analyse it: deflator, growth, per capita, component shares, ranking and a "
                "full year summary.",
        before=["Know which year you want to work on.",
                "Nominal GDP can be a single amount or built from sectors: GDP = C + I + G + (X - M).",
                "Real GDP needs a base year; each sector uses the base-year price times this year's quantity."],
        steps=["Open GDP Management in the sidebar.",
               "Click Nominal GDP (or Real GDP), enter the year, then choose 'Add Full' or 'Add by Item'.",
               "By item: pick a component tab, press Add, choose the sector, type price and quantity.",
               "Click any analysis card (GDP Deflator, GDP Growth Rate...), fill the year and press Run.",
               "Answer Yes or No to 'Save this result?'. The result screen then shows the details; press OK."],
        tips=["Real GDP growth only compares years with the SAME base year.",
              "GDP per capita is GDP (in Rs.) divided by the population (typed in millions, so multiplied by 1,000,000), so the answer is Rs. per person.",
              "Summary and Detailed Analysis shows everything about one year on a single screen."]),
    "inflation": dict(
        title="Inflation",
        purpose="Measure inflation from the GDP deflator or the CPI, compare years, convert purchasing power and work "
                "out real and nominal interest rates.",
        before=["Inflation needs two consecutive years of the same price index.",
                "The CPI can be PBS-weighted, a custom basket or a typed published value (see the CPI guide)."],
        steps=["Open Inflation in the sidebar.",
               "Calculate Inflation for a Year: choose the year and the method (GDP deflator or CPI) and press Run.",
               "Annual Inflation History lists every year at once.",
               "Purchasing Power Calculator: enter an amount, its year and the year to compare with.",
               "Interest Rates: convert between real and nominal rates using a CPI inflation or a typed inflation."],
        tips=["The CPI kinds are never mixed: both years must be the same kind.",
              "If the previous year's CPI is missing the program offers to add it."]),
    "cpi": dict(
        title="Consumer Price Index (CPI)",
        purpose="Build a CPI in one of three separate ways: PBS-weighted, Custom Laspeyres basket, or a typed published index.",
        before=["PBS-weighted: choose a base year and type base-year prices of the items you track.",
                "Custom basket: choose a base year, add items with a unit, a fixed base quantity Q0 and a base price P0.",
                "Manual: just the published CPI number for a year."],
        steps=["Open Inflation > Consumer Price Index (CPI).",
               "PBS-weighted: pick a group, then enter base prices and the selected year's prices; missing prices are "
               "left out, never counted as zero.",
               "Custom Laspeyres: add basket items, then enter the current-year price of each item.",
               "Manual: enter the year and the published CPI value.",
               "Stored CPI values shows every year with its kind and inflation."],
        tips=["PBS weights are the fixed official 2015-16 national group weights; you never type a weight.",
              "A year holds only one kind of CPI. A manual CPI and item prices are never mixed in the same year.",
              "The custom basket is locked once prices exist, so old results stay valid."]),
    "other": dict(
        title="Other Economic Analysis",
        purpose="Trade balance, budget balance, consumption, national saving, economic ratios and the misery index.",
        before=["Trade, consumption, saving and ratios need nominal GDP entered by item.",
                "Saving also needs tax revenue and transfers; the budget needs government revenue."],
        steps=["Open Other Economic Analysis in the sidebar.",
               "Click a card, choose the year (or all years where offered) and press Run.",
               "If something is missing, a window asks you to enter it now.",
               "Choose Yes or No to save, then read the result screen and press OK."],
        tips=["Y (national income) is approximated by GDP.",
              "Budget balance uses typed expenditure if you entered it, otherwise government spending G."]),
    "forecast": dict(
        title="Forecasting",
        purpose="Extend a stored indicator into the next 1 to 5 years with a moving average or a linear regression, "
                "with a back-test of the error.",
        before=["Store the indicator for at least 2 years (5 or more is better).",
                "You can forecast real GDP growth, CPI inflation, nominal GDP or population."],
        steps=["Open Forecasting and click Run a Forecast.",
               "Choose the indicator, the method (and window), the start and end year, and the horizon.",
               "Read the table, the chart and the back-test errors (MAE, RMSE) in the result screen."],
        tips=["A forecast is an estimate, not a promise.",
              "Try Sample Forecast to practise on built-in demo numbers without touching your data."]),
    "relationship": dict(
        title="Relationship Analysis",
        purpose="Measure how two indicators move together: Pearson correlation, regression line and R-squared.",
        before=["You need at least 3 years where BOTH indicators exist (5 or more is better)."],
        steps=["Open Relationship Analysis and pick a pair, for example GDP growth vs unemployment.",
               "Enter the start and end year (and optionally an x value to predict y).",
               "Read r, the regression line and the scatter chart."],
        tips=["Correlation does not prove causation.", "Years with a missing value are skipped and listed."]),
    "intl": dict(
        title="International Comparison",
        purpose="Compare Pakistan with other countries using a World Bank style CSV file.",
        before=["Download a World Bank indicator CSV (columns: Country Name, Country Code, Indicator Name, Indicator "
                "Code, 1960 ... latest year)."],
        steps=["Open International Comparison and click Load World Bank CSV; choose the file.",
               "Click Compare Countries, choose the countries and the year range.",
               "Read the table and chart in the result screen."],
        tips=["This is the only module that is not Pakistan-only.", "Blank cells in the file are treated as missing."]),
    "data": dict(
        title="Data Management",
        purpose="Browse every stored table, check completeness, edit simple inputs, delete years, undo, load CSV files, "
                "save the data file and change settings.",
        before=["Nothing - this is where all stored data can be seen and fixed."],
        steps=["Open Data Management in the sidebar.",
               "Browse Tables: choose a table (for example Nominal GDP) to see all years at once.",
               "Edit Simple Inputs: choose the input, the year and Add/Update or Delete.",
               "Load CSV File: choose the data type and the file.",
               "Save Data File Now writes everything to disk."],
        tips=["Columns marked 'calc' are calculated, not typed.",
              "Load Demo Data fills the program with ILLUSTRATIVE numbers (not official statistics) so you can try it.",
              "Undo Last Change can also bring back a deleted year."]),
    "dsa": dict(
        title="DSA Laboratory",
        purpose="Watch every hand-written data structure and algorithm of the project work.",
        before=["Nothing is needed; the demos use sample numbers and your own data's structure statistics."],
        steps=["Open DSA Laboratory and click a card (Dynamic Array, Linked List, Stack, Queue, BST, Hash Table, "
               "Min-Heap, Sorting, Searching, Complexities, Statistics).",
               "Read the result screen: it explains each step and where the structure is used."],
        tips=["Statistics of My Data shows the real BST height and hash table load of your data."]),
    "reports": dict(
        title="Reports",
        purpose="Create formatted text reports for one year or all years, and review the calculation history.",
        before=["Enter the data the report needs; missing items are printed as N/A."],
        steps=["Open Reports and click a report card.",
               "Choose one year or all years and press Run.",
               "Answer the Save question; the report is always shown on screen.",
               "Calculation History and Saved Reports List show what you did before."],
        tips=["Reports are saved in data/reports."]),
    "formulas": dict(
        title="Formulas",
        purpose="A read-only list of every formula the program uses, with its meaning and a worked example.",
        before=["Nothing is needed."],
        steps=["Open Formulas and click a group, or Show All."],
        tips=["Use it to check a result by hand."]),
}


def module_guide_result(key):
    g = MODULE_GUIDES[key]
    r = Result("User Guide - " + g["title"], "", file_base="Guide_" + key)
    r.heading("What this module does")
    r.text(g["purpose"])
    r.heading("Before you start")
    for s in g["before"]:
        r.text("- " + s)
    r.heading("Step by step")
    for i, s in enumerate(g["steps"], 1):
        r.text("%d. %s" % (i, s))
    r.heading("Tips")
    for s in g["tips"]:
        r.text("- " + s)
    return r


# --------------------------------------------------------------------------------- action help
_RUN = " Then answer the Save question (Yes or No); the result screen always appears - press OK to close it."

ACTION_HELP = {
    "analysis.run": "Pick one year, or 'All years' to review everything you have entered. You get a plain-English analysis in three "
                    "sections: GDP (growth, what GDP is made of and which factor is biggest), Inflation (CPI and deflator, how high, "
                    "rising or falling) and Other Economic Analysis (trade, budget, saving, misery index). Items that cannot be "
                    "calculated are shown as N/A with the reason; they are never counted as zero.",
    "gdp.nominal": "Choose the year, then 'Add Full' to type the total GDP or 'Add by Item' to enter sectors under "
                   "Consumption, Investment, Government, Exports and Imports. GDP = C + I + G + (X - M).",
    "gdp.real": "Choose the year and the BASE year. Each sector uses the base-year price times this year's quantity, so "
                "the result is GDP at constant prices. Use 'Fill from nominal' to copy the nominal quantities.",
    "gdp.deflator": "Choose a year. The deflator is nominal GDP / real GDP x 100. If either GDP is missing you are asked "
                    "to enter it." + _RUN,
    "gdp.search": "Search one year, the latest year, or show all years in one table with shares and per-capita GDP." + _RUN,
    "gdp.percapita": "Choose one year or all years and nominal or real GDP. GDP (Rs.) / (population in millions x 1,000,000) = "
                     "Rs. per person. Missing population is requested." + _RUN,
    "gdp.growth": "Choose one year or all years and real or nominal growth. Real growth compares only years with the same "
                  "base year." + _RUN,
    "gdp.contribution": "Choose a year to see how much Consumption, Investment, Government and Net exports contribute to "
                        "GDP, with sector shares. Needs GDP entered by item." + _RUN,
    "gdp.ranking": "Pick a measure and an order to rank all years (merge sort). Enter K to also see the top or bottom K "
                   "years with a heap (0 = skip)." + _RUN,
    "gdp.summary": "Choose a year for a full picture: GDP, deflator, growth, per capita, components and observations." + _RUN,
    "infl.calculate": "Choose the year and the method: GDP deflator or CPI. Missing values can be entered on the spot." + _RUN,
    "infl.history": "Shows CPI, CPI inflation, deflator and deflator inflation for every stored year." + _RUN,
    "infl.compare": "Choose the method and type the years to compare, separated by commas (for example 2020, 2021, 2022). "
                    "The table also shows the change between rows." + _RUN,
    "infl.ranking": "Rank all years by CPI or deflator inflation; optionally find the top or bottom K years." + _RUN,
    "infl.purchasing": "Type an amount, its year and the year to compare. Value in year B = amount x CPI(B) / CPI(A). "
                       "Both CPIs must be of the same kind." + _RUN,
    "infl.summary": "Choose CPI or deflator inflation to see the average, lowest, highest, latest and the trend." + _RUN,
    "infl.interest_real": "Real rate = (1 + nominal) / (1 + inflation) - 1. Take the inflation from a year's CPI or type it. "
                          "You may save the nominal rate for the year." + _RUN,
    "infl.interest_nominal": "Nominal rate = (1 + real) x (1 + inflation) - 1. Take the inflation from a year's CPI or type it."
                             + _RUN,
    "infl.cpi": "Opens the CPI module: PBS-weighted CPI, Custom Laspeyres basket, a typed published CPI, and the list of "
                "stored CPI values.",
    "cpi.pbs": "Choose a base year and enter base-year prices, then the prices of the selected year, group by group. "
               "Official fixed PBS weights are used; missing prices are left out.",
    "cpi.custom": "Create your own basket: items with a unit, a fixed quantity Q0 and a base price P0, then enter each "
                  "year's prices. CPI = sum(Pt x Q0) / sum(P0 x Q0) x 100.",
    "cpi.manual": "Type a published CPI index for a year. It is stored as ONE number and is never mixed with calculated CPIs.",
    "cpi.overview": "Shows every stored CPI with its kind and inflation. You can also compare the CPI of two years." + _RUN,
    "other.trade": "Choose one year or all years. Trade balance = exports - imports; a positive result is a surplus. "
                   "Needs GDP entered by item." + _RUN,
    "other.budget": "Choose a year. Budget balance = government revenue - government expenditure. Missing revenue is "
                    "requested." + _RUN,
    "other.consumption": "Choose one year or all years to see consumption, its share of GDP and its sectors." + _RUN,
    "other.saving": "Choose a year. Needs tax revenue, transfers, consumption and government spending. Shows private, "
                    "public and national saving and the saving rate." + _RUN,
    "other.ratios": "Choose a year for trade openness (X + M) / GDP, investment rate I / GDP and government size G / GDP."
                    + _RUN,
    "other.misery": "Choose a year and where inflation comes from (CPI or deflator). Misery index = inflation + "
                    "unemployment." + _RUN,
    "fc.run": "Choose the indicator, the method (moving average needs a window of 2 to 5), the historical start and end "
              "year and the horizon (1 to 5 years). The result shows the table, a chart and the back-test errors." + _RUN,
    "fc.guide": "A three-part guide to forecasting: the idea, the methods, and how to read the result.",
    "fc.examples": "Two worked examples with illustrative numbers.",
    "fc.sample": "Runs a forecast on built-in ILLUSTRATIVE numbers. It never reads or changes your data.",
    "rel.growth_unemp": "Enter the start and end year. Years where either value is missing are skipped. Optionally enter an "
                        "unemployment value to predict GDP growth." + _RUN,
    "rel.infl_growth": "Choose CPI or deflator inflation, then the year range. Shows Pearson r, the regression line and "
                       "a scatter chart." + _RUN,
    "rel.inv_growth": "Enter the year range. Compares investment as a % of GDP with real GDP growth." + _RUN,
    "rel.exp_growth": "Enter the year range. Compares exports as a % of GDP with real GDP growth." + _RUN,
    "rel.cons_growth": "Enter the year range. Compares consumption as a % of GDP with real GDP growth." + _RUN,
    "intl.load": "Load a World Bank style CSV file (columns: Country Name, Country Code, Indicator Name, Indicator Code, "
                 "1960 ... latest year).",
    "intl.compare": "Choose the countries and the year range to compare Pakistan with them. Needs a loaded file." + _RUN,
    "data.browse": "Choose a table (Nominal GDP, Real GDP, Deflator and growth, Population, CPI, National saving, Government "
                   "finance, Unemployment and interest, Sector entries, Custom basket) to see all years in one table. "
                   "Columns marked 'calc' are calculated." + _RUN,
    "data.fulldata": "Shows ALL the data stored in the portal for every year, sorted by year: GDP, prices, population, "
                     "government finance, saving, every sector, and the CPI prices. Afterwards it asks whether you want to "
                     "save the report as a text file." + _RUN,
    "data.complete": "Shows which values are ok or MISSING for every year." + _RUN,
    "data.edit": "Choose the input and the year, then Add / Update or Delete. A manual CPI is never mixed with item prices.",
    "data.delete": "Choose a year to delete EVERYTHING stored for it. You can bring it back with Undo.",
    "data.undo": "Reverses the last change (an edit, an entry or a deleted year).",
    "data.csv": "Choose what the file contains and pick a CSV file with two columns: year,value. Bad rows are rejected "
                "and listed.",
    "data.search": "Find one year or list all stored years in order.",
    "data.save": "Writes all data to the data file on disk.",
    "data.settings": "Change the value label (for example Rs.) and whether the program asks 'Save this result?'.",
    "data.demo": "Loads built-in ILLUSTRATIVE demo numbers (not official statistics) so you can try every module. "
                 "It asks before replacing existing data.",
    "dsa.array": "Watch a dynamic array double its capacity." + _RUN,
    "dsa.list": "See how a linked list inserts and removes nodes." + _RUN,
    "dsa.stack": "See last-in-first-out behaviour (used for Undo)." + _RUN,
    "dsa.queue": "See first-in-first-out behaviour (used for CSV rows)." + _RUN,
    "dsa.bst": "See a binary search tree: traversal, search path, range query and chain vs balanced." + _RUN,
    "dsa.hash": "See hashing, collisions and rehashing." + _RUN,
    "dsa.heap": "See a min-heap and the Top-K method." + _RUN,
    "dsa.sort": "Compare four sorting algorithms on 10 and on 2000 numbers." + _RUN,
    "dsa.search": "Compare linear and binary search steps." + _RUN,
    "dsa.complexity": "A table of the time complexity of every structure and algorithm." + _RUN,
    "dsa.stats": "Statistics of the structures holding your real data." + _RUN,
    "rep.nominal": "Choose one year or all years for a nominal GDP report." + _RUN,
    "rep.real": "Choose one year or all years for a real GDP report." + _RUN,
    "rep.both": "Choose one year or all years for a nominal and real GDP report." + _RUN,
    "rep.inflation": "Choose one year or all years for an inflation report." + _RUN,
    "rep.other": "Choose one year or all years for a trade, budget and saving report." + _RUN,
    "rep.profile": "Choose one year or all years for an Economic Year Profile (every indicator with its status)." + _RUN,
    "rep.history": "Shows every calculation you have run (date, calculation, formula, result).",
    "rep.saved": "Lists the report files saved so far.",
    "frm.gdp": "Read-only list of GDP formulas with worked examples.",
    "frm.inflation": "Read-only list of inflation formulas with worked examples.",
    "frm.other": "Read-only list of saving, budget and ratio formulas.",
    "frm.stats": "Read-only list of forecasting and relationship formulas.",
    "frm.all": "Every formula in one list.",
}


# --------------------------------------------------------------------------------- forecasting guide
def forecast_guide_result():
    r = Result("Forecasting User Guide", "The idea, the methods, reading the result", file_base="Guide_Forecasting")
    r.heading("1. The idea")
    r.text("Forecasting means estimating a FUTURE value (for example next year's inflation) by looking at what happened "
           "in PAST years.\nIt gives a rough idea of where an indicator is heading, which helps in planning and in asking "
           "'what if the recent pattern continues?'.\nThe program looks at the numbers you already stored (one value per "
           "year) and extends the pattern forward. More years of data usually give a more trustworthy estimate.")
    r.text("You can forecast four things: Real GDP growth (%), CPI inflation (%), Nominal GDP and Population (millions). "
           "Each needs its own data stored for several years (for CPI inflation: the CPI of each year AND the year before it).")
    r.heading("2. The methods")
    r.text("Method 1 - Moving average (window 2 to 5): the forecast is the average of the last k known values. For a 2nd "
           "forecast year the first forecast is used as if it were known. Needs at least k years. Good for steady or jumpy "
           "series; it reacts slowly to trends.")
    r.text("Method 2 - Linear regression on the year: a straight line value = a + b x year is fitted through all the years "
           "in your window and extended forward. Needs at least 2 years. Good when the series rises or falls steadily.")
    r.text("How to run: Forecasting > Run a Forecast; choose the indicator, the method (and window), the start and end "
           "year and the horizon (1 to 5). At least 2 years (regression) or k years (moving average) are needed; 5 or more "
           "consecutive years are recommended. Years with no value are skipped, never treated as zero; if there are gaps "
           "you can choose to use only the latest run of consecutive years.")
    r.heading("3. Reading the result")
    r.text("The result lists the actual years followed by the FORECAST years, with a chart.")
    r.text("Back-test (MAE and RMSE): the program hides the last 1 to 3 known years, forecasts them with the same method and "
           "compares with what really happened. MAE = average size of the mistakes (smaller is better). RMSE = like MAE but "
           "big mistakes count more (always >= MAE). The method with the smaller error did better on past data.")
    r.note("A forecast is only an ESTIMATE. It assumes the recent pattern continues and cannot know about policy changes, "
           "shocks or crises. Treat it as a guide, not a promise.")
    return r


def forecast_examples_result():
    r = Result("Forecasting - Worked Examples", "Illustrative numbers, not real data", file_base="Guide_ForecastExamples")
    r.heading("Example 1 - Moving average, window 3, horizon 1")
    r.text("Illustrative inflation (%): 2019 = 10, 2020 = 12, 2021 = 11, 2022 = 13, 2023 = 14.\n"
           "Last 3 values: 11, 13, 14.  Forecast 2024 = (11 + 13 + 14) / 3 = 12.67 %")
    r.heading("Example 2 - Linear regression, horizon 1")
    r.text("Illustrative population-style values: 2019 = 10, 2020 = 12, 2021 = 13, 2022 = 15, 2023 = 16.\n"
           "Mean year = 2021, mean value = 13.2, slope b = 15 / 10 = 1.5, so a + b x year passes through (2021, 13.2).\n"
           "Forecast 2024 = 13.2 + 1.5 x (2024 - 2021) = 17.70")
    r.note("Choose 'Try Sample Forecast' in the Forecasting module to let the program run both examples for you.")
    return r
