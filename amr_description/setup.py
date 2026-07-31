from setuptools import find_packages, setup
import os
from glob import glob

package_name = 'amr_description'

setup(
    name=package_name,
    version='0.0.0',
    packages=find_packages(exclude=['test']),
    data_files=[
        ('share/ament_index/resource_index/packages',
            ['resource/amr_description']),
        ('share/amr_description', ['package.xml']),
        # FIXED: use glob so all files in these folders are included automatically
        ('share/amr_description/urdf', glob('urdf/*')),
        ('share/amr_description/launch', glob('launch/*')),
        ('share/amr_description/rviz', glob('rviz/*')),  # ADDED: rviz config folder
    ],
    install_requires=['setuptools'],
    zip_safe=True,
    maintainer='shahid',
    maintainer_email='ss7913929@gmail.com',
    description='AMR robot description package',
    license='Apache-2.0',
    extras_require={
        'test': [
            'pytest',
        ],
    },
    entry_points={
        'console_scripts': [
        ],
    },
)
