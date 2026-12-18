from glob import glob

from setuptools import find_packages, setup

package_name = 'lab5'

setup(
    name=package_name,
    version='0.0.0',
    packages=find_packages(exclude=['test']),
    data_files=[
        ('share/ament_index/resource_index/packages', ['resource/' + package_name]),
        ('share/' + package_name, ['package.xml']),
        ('share/' + package_name + '/launch', glob('launch/*.launch.py')),
        ('share/' + package_name + '/config', glob('config/*.yaml')),
    ],
    install_requires=['setuptools'],
    zip_safe=True,
    maintainer='Teollan',
    maintainer_email='djteoprofesional@gmail.com',
    description='Physics simulation and behaviour testing of TurtleBot3 in Gazebo Sim.',
    license='TODO: License declaration',
    entry_points={
        'console_scripts': [
            'drive_test = lab5.drive_test:main',
        ],
    },
)
