import matplotlib.pyplot as plt
import numpy as np

physx = np.array(["Very Realistic","Fairly Realistic", "Neutral","Somewhat Realistic","Not at All Realistic"])
physy = np.array([4,10,1,0,0])

fig, ax = plt.subplots(layout = 'tight',figsize = (3.5, 2))
y_pos = np.arange(len(physx))

ax.barh(y_pos, physy, align='center', color = 'k')
ax.set_yticks(y_pos, labels=physx)
ax.invert_yaxis()  # labels read top-to-bottom
ax.set_xticks([0,5,10])
ax.set_xlabel('Number of Responses')
#ax.set_title('How realistically does the model portray an infected laceration wound?', fontsize = 'medium')

plt.show()
fig.savefig('/Users/alex/Desktop/IEEE_Aleah/realism.png', dpi=3000)

trainx = np.array(["Strongly Agree","Somewhat Agree", "Neutral","Somewhat Disagree","Strongly Disagree"])
trainy= np.array([8,5,1,1,0])

fig, ax = plt.subplots(layout = 'tight',figsize = (3.5, 2))
y_pos = np.arange(len(trainx))

ax.barh(y_pos, trainy, align='center',color = 'k')
ax.set_yticks(y_pos, labels=trainx)
ax.invert_yaxis()  # labels read top-to-bottom
ax.set_xticks([0,5,10])
ax.set_xlabel('Number of Responses')
#ax.set_title('How much do you agree with the statement that this module has value for training in the recognition of the signs of infection?', fontsize = 'medium')

plt.show()
fig.savefig('/Users/alex/Desktop/IEEE_Aleah/train.png', dpi=3000)
learnx = np.array(["Makes It Much Better","Makes It Slightly Better", "No Change","Makes It Slightly Worse","Makes it Much Worse"])
learny= np.array([11,3,1,0,0])

fig, ax = plt.subplots(layout = 'tight',figsize = (3.5, 2))
y_pos = np.arange(len(learnx))

ax.barh(y_pos, learny, align='center',color = 'k')
ax.set_yticks(y_pos, labels=learnx)
ax.invert_yaxis()  # labels read top-to-bottom
ax.set_xticks([0,5,10])
ax.set_xlabel('Number of Responses')
#ax.set_title('Rate how much you think the dynamic aspect of the model affects the learning expereince of the simulation when compared to a static infected wound model that does not change.', fontsize = 'medium')

plt.show()
fig.savefig('/Users/alex/Desktop/IEEE_Aleah/learn.png', dpi=3000)